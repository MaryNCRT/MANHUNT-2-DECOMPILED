// The script machine's basic opcodes: moving values between registers, stack and globals,
// whole-number arithmetic, comparing and jumping.
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CScriptVM.h"

// CScriptVM::state
enum ScriptState : int32_t {
    kScriptHalted = 0,
    kScriptEventHandled = 6,  // the event's handler has ended
};

// CScriptVM::opcode, the commands CScriptVM_ExecuteBasicOps handles. "A" and "B" are registers
// named by operands. A "local" lies on the machine's stack, below the frame offset.
enum ScriptBasicOp : int32_t {
    kOpHalt = 0x0E,
    kOpPop = 0x0F,
    kOpPush = 0x10,
    kOpMove = 0x11,
    kOpLoadConstant = 0x12,
    kOpLoadLocal = 0x13,
    kOpLoadData = 0x14,
    kOpStoreLocal = 0x15,
    kOpStoreData = 0x16,
    kOpStoreIndirect = 0x17,
    kOpLoadIndirect = 0x18,
    kOpCopyIndirect = 0x19,
    kOpStoreLevelGlobal = 0x1A,
    kOpLoadLevelGlobal = 0x1B,
    kOpLevelGlobalAddress = 0x1C,
    kOpStoreGameGlobal = 0x1D,
    kOpLoadGameGlobal = 0x1E,
    kOpGameGlobalAddress = 0x1F,
    kOpStackAddress = 0x20,
    kOpDataAddress = 0x21,
    kOpLocalAddress = 0x22,
    kOpCompare = 0x23,
    kOpCompareConstant = 0x24,
    kOpAnd = 0x25,
    kOpAndConstant = 0x26,
    kOpOr = 0x27,
    kOpOrConstant = 0x28,
    kOpXorConstant = 0x29,
    kOpNegate = 0x2A,
    kOpIncrement = 0x2B,
    kOpDecrement = 0x2C,
    kOpIncrementData = 0x2D,
    kOpDecrementData = 0x2E,
    kOpIncrementLocal = 0x2F,
    kOpDecrementLocal = 0x30,
    kOpAdd = 0x31,
    kOpAddConstant = 0x32,
    kOpSubtract = 0x33,
    kOpSubtractConstant = 0x34,
    kOpMultiply = 0x35,
    kOpDivide = 0x36,
    kOpModulo = 0x37,
    kOpNothing1 = 0x38,
    kOpJump1 = 0x39,
    kOpReturn = 0x3A,
    kOpEndEvent = 0x3B,
    kOpJump2 = 0x3C,
    kOpJumpIfLess = 0x3D,
    kOpJumpIfLessOrEqual = 0x3E,
    kOpJumpIfEqual = 0x3F,
    kOpJumpIfNotEqual = 0x40,
    kOpJumpIfGreaterOrEqual = 0x41,
    kOpJumpIfGreater = 0x42,
    kOpNothing2 = 0x43,
    kOpCopyMemory = 0x44,
    kOpCompareMemory = 0x45,
    kOpHalt2 = 0x46,
};

// Registers with a fixed job. Register 0 is CScriptVM::programCounter, 9 is stackOffset.
enum ScriptRegister : int32_t {
    kRegResult = 1,
    kRegCount = 3,  // bytes, for the memory commands
    kRegLeft = 4,   // left side of a division or a memory command
};

extern "C" {
extern CEScriptManager* g_LevelScriptManager_0078F700;
extern CEScriptManager* g_GameScriptManager_0078F704;

// Each reads the next word of the code into one operand of the machine (6C, 70, 74, 78).
// @abi 0x005E0830 void(ecx)
void Sub_005E0830(void* self);
// @abi 0x005E0850 void(ecx)
void Sub_005E0850(void* self);
// @abi 0x005E0870 void(ecx)
void ScriptVM_t_ReadOperand74_005E0870(CScriptVM* self);
// @abi 0x005E0890 void(ecx)
void ScriptVM_t_ReadOperand78_005E0890(CScriptVM* self);
// @abi 0x005E0980 eax(ecx)
word_t ScriptVM_t_PopIntParam_005E0980(CScriptVM* self);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
}

// ---- Registers and memory of the machine ----

// The compiled scripts count on 32-bit registers, also where one holds an address. A 64-bit
// build has to keep script memory within the low 4 GB, or translate addresses here.
static uint32_t& Register(CScriptVM* vm, int32_t index)
{
    return AT(uint32_t, vm, 0x38 + index * 4);
}

static uint8_t* RegisterAddress(CScriptVM* vm, int32_t index)
{
    return (uint8_t*)(uintptr_t)Register(vm, index);
}

static uint32_t ToRegisterValue(const uint8_t* address)
{
    return (uint32_t)(uintptr_t)address;
}

static int32_t& RegisterA(CScriptVM* vm)
{
    return AT(int32_t, vm, 0x6C);
}

static int32_t& RegisterB(CScriptVM* vm)
{
    return AT(int32_t, vm, 0x70);
}

static int32_t& Operand1(CScriptVM* vm)
{
    return AT(int32_t, vm, 0x74);
}

static int32_t& Operand2(CScriptVM* vm)
{
    return AT(int32_t, vm, 0x78);
}

static uint32_t& ValueA(CScriptVM* vm)
{
    return Register(vm, RegisterA(vm));
}

static uint32_t& ValueB(CScriptVM* vm)
{
    return Register(vm, RegisterB(vm));
}

static uint8_t* LocalAddress(CScriptVM* vm, int32_t offset)
{
    int32_t frameOffset = AT(int32_t, vm, 0x60);
    return vm->stack + (frameOffset - offset);
}

static uint8_t* DataAddress(CScriptVM* vm, int32_t offset)
{
    return (uint8_t*)vm->data + offset;
}

static uint8_t* GlobalAddress(CEScriptManager* manager, int32_t offset)
{
    return (uint8_t*)manager->globals + offset;
}

// Adds to a variable of up to 4 bytes (the original does not check the size).
static void AddToVariable(uint8_t* variable, uint32_t size, uint32_t amount)
{
    uint32_t value = 0;
    memcpy(&value, variable, size);
    value += amount;
    memcpy(variable, &value, size);
}

// Returns -1, 0 or 1 like memcmp, which the original has inlined here.
static int32_t CompareMemory(const uint8_t* left, const uint8_t* right, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) {
        if (left[i] != right[i]) {
            return left[i] > right[i] ? 1 : -1;
        }
    }
    return 0;
}

static void JumpIf(CScriptVM* vm, bool condition)
{
    if (condition) {
        vm->programCounter = Operand1(vm);
    }
}

// ---- Opcodes ----

// Runs the opcodes 0x0E to 0x46. Others are ignored.
// @fn 0x005DD650 void(ecx)
extern "C" void CScriptVM_ExecuteBasicOps_005DD650(CScriptVM* self)
{
    switch (self->opcode) {
    case kOpHalt:
    case kOpHalt2:
        self->state = kScriptHalted;
        break;

    // Stack and registers
    case kOpPop:
        Sub_005E0830(self);
        ValueA(self) = AT(uint32_t, self->stack, self->stackOffset);
        self->stackOffset += 4;  // after the store, which may have set this very register
        break;
    case kOpPush:
        self->stackOffset -= 4;
        Sub_005E0830(self);
        AT(uint32_t, self->stack, self->stackOffset) = ValueA(self);
        break;
    case kOpMove:
        Sub_005E0850(self);
        Sub_005E0830(self);
        ValueB(self) = ValueA(self);
        break;
    case kOpLoadConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ValueA(self) = (uint32_t)Operand2(self);
        break;

    // Variables of the script
    case kOpLoadLocal:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        memcpy(&ValueA(self), LocalAddress(self, Operand2(self)), (uint32_t)Operand1(self));
        break;
    case kOpLoadData:
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        // Here the first operand is the offset and the second the size.
        memcpy(&ValueB(self), DataAddress(self, Operand1(self)), (uint32_t)Operand2(self));
        break;
    case kOpStoreLocal:
        ScriptVM_t_ReadOperand74_005E0870(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        Sub_005E0830(self);
        memcpy(LocalAddress(self, Operand2(self)), &ValueA(self), (uint32_t)Operand1(self));
        break;
    case kOpStoreData:
        ScriptVM_t_ReadOperand74_005E0870(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        Sub_005E0830(self);
        memcpy(DataAddress(self, Operand2(self)), &ValueA(self), (uint32_t)Operand1(self));
        break;

    // Through an address in a register
    case kOpStoreIndirect:
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0850(self);
        Sub_005E0830(self);
        memcpy(RegisterAddress(self, RegisterB(self)), &ValueA(self), (uint32_t)Operand1(self));
        break;
    case kOpLoadIndirect:
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0830(self);
        memcpy(&ValueB(self), RegisterAddress(self, RegisterA(self)), (uint32_t)Operand1(self));
        break;
    case kOpCopyIndirect:
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0850(self);
        Sub_005E0830(self);
        memcpy(RegisterAddress(self, RegisterB(self)), RegisterAddress(self, RegisterA(self)),
               (uint32_t)Operand1(self));
        break;

    // Variables of the level's script and of the game's script
    case kOpStoreLevelGlobal:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        memcpy(GlobalAddress(g_LevelScriptManager_0078F700, Operand2(self)), &ValueA(self), (uint32_t)Operand1(self));
        break;
    case kOpLoadLevelGlobal:
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0830(self);
        memcpy(&ValueA(self), GlobalAddress(g_LevelScriptManager_0078F700, Operand2(self)), (uint32_t)Operand1(self));
        break;
    case kOpLevelGlobalAddress:
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        ValueB(self) = ToRegisterValue(GlobalAddress(g_LevelScriptManager_0078F700, Operand2(self)));
        break;
    case kOpStoreGameGlobal:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        memcpy(GlobalAddress(g_GameScriptManager_0078F704, Operand2(self)), &ValueA(self), (uint32_t)Operand1(self));
        break;
    case kOpLoadGameGlobal:
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0830(self);
        memcpy(&ValueA(self), GlobalAddress(g_GameScriptManager_0078F704, Operand2(self)), (uint32_t)Operand1(self));
        break;
    case kOpGameGlobalAddress:
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        ValueB(self) = ToRegisterValue(GlobalAddress(g_GameScriptManager_0078F704, Operand2(self)));
        break;

    // Addresses, copied with a size given by the script
    case kOpStackAddress: {
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        Sub_005E0830(self);
        uint32_t address = ToRegisterValue(self->stack + (int32_t)ValueA(self));
        memcpy(&ValueB(self), &address, (uint32_t)Operand1(self));
        break;
    }
    case kOpDataAddress: {
        ScriptVM_t_ReadOperand78_005E0890(self);
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        uint32_t address = ToRegisterValue(DataAddress(self, Operand1(self)));
        memcpy(&ValueB(self), &address, (uint32_t)Operand2(self));
        break;
    }
    case kOpLocalAddress: {
        ScriptVM_t_ReadOperand78_005E0890(self);
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        uint32_t address = ToRegisterValue(LocalAddress(self, Operand1(self)));
        memcpy(&ValueB(self), &address, (uint32_t)Operand2(self));
        break;
    }

    // Comparing and logic
    case kOpCompare:
        Sub_005E0830(self);
        Sub_005E0850(self);
        self->compareResult = (int32_t)(ValueA(self) - ValueB(self));
        break;
    case kOpCompareConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        self->compareResult = (int32_t)(ValueA(self) - (uint32_t)Operand1(self));
        break;
    case kOpAnd:
        Sub_005E0830(self);
        Sub_005E0850(self);
        self->result = ValueA(self) != 0 && ValueB(self) != 0;
        break;
    case kOpAndConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        self->result = ValueA(self) != 0 && Operand1(self) != 0;
        break;
    case kOpOr:
        Sub_005E0830(self);
        Sub_005E0850(self);
        self->result = ValueA(self) != 0 || ValueB(self) != 0;
        break;
    case kOpOrConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        self->result = ValueA(self) != 0 || Operand1(self) != 0;
        break;
    case kOpXorConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        ValueA(self) ^= (uint32_t)Operand1(self);
        break;

    // Arithmetic
    case kOpNegate:
        Sub_005E0830(self);
        ValueA(self) = 0u - ValueA(self);
        break;
    case kOpIncrement:
        Sub_005E0830(self);
        ValueA(self) += 1;
        break;
    case kOpDecrement:
        Sub_005E0830(self);
        ValueA(self) -= 1;
        break;
    case kOpIncrementData:
    case kOpDecrementData: {
        ScriptVM_t_ReadOperand74_005E0870(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        uint32_t amount = self->opcode == kOpIncrementData ? 1u : 0xFFFFFFFFu;
        AddToVariable(DataAddress(self, Operand2(self)), (uint32_t)Operand1(self), amount);
        break;
    }
    case kOpIncrementLocal:
    case kOpDecrementLocal: {
        ScriptVM_t_ReadOperand74_005E0870(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        uint32_t amount = self->opcode == kOpIncrementLocal ? 1u : 0xFFFFFFFFu;
        // Unlike the other commands on locals, this one counts the offset to the variable's end.
        uint8_t* variable = LocalAddress(self, Operand2(self)) - Operand1(self);
        AddToVariable(variable, (uint32_t)Operand1(self), amount);
        break;
    }
    case kOpAdd:
        Sub_005E0830(self);
        Sub_005E0850(self);
        ValueA(self) += ValueB(self);
        break;
    case kOpAddConstant:
        Sub_005E0850(self);
        ScriptVM_t_ReadOperand74_005E0870(self);
        ValueB(self) += (uint32_t)Operand1(self);
        break;
    case kOpSubtract:
        Sub_005E0830(self);
        Sub_005E0850(self);
        ValueA(self) -= ValueB(self);
        break;
    case kOpSubtractConstant:
        Sub_005E0830(self);
        ScriptVM_t_ReadOperand78_005E0890(self);
        ValueA(self) -= (uint32_t)Operand2(self);
        break;
    case kOpMultiply:
        Sub_005E0830(self);
        self->result = (int32_t)(ValueA(self) * (uint32_t)self->result);
        break;
    case kOpDivide:
        if (self->result == 0) {
            aAI_EntityInterface_NullStub_ret4_004670B0(1);  // an error report, empty in this build (?)
        } else {
            self->result = (int32_t)Register(self, kRegLeft) / self->result;
        }
        break;
    case kOpModulo:
        // The original does not check for zero here.
        self->result = (int32_t)Register(self, kRegLeft) % self->result;
        break;

    // Jumps
    case kOpNothing1:
    case kOpNothing2:
        break;
    case kOpJump1:
    case kOpJump2:
        ScriptVM_t_ReadOperand74_005E0870(self);
        self->programCounter = Operand1(self);
        break;
    case kOpReturn: {
        // Takes the return address off the stack, then the arguments.
        ScriptVM_t_ReadOperand74_005E0870(self);
        int32_t returnOffset = (int32_t)ScriptVM_t_PopIntParam_005E0980(self);
        self->stackOffset += Operand1(self);
        self->programCounter = returnOffset;
        break;
    }
    case kOpEndEvent:
        self->state = kScriptEventHandled;
        break;
    case kOpJumpIfLess:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult < 0);
        break;
    case kOpJumpIfLessOrEqual:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult <= 0);
        break;
    case kOpJumpIfEqual:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult == 0);
        break;
    case kOpJumpIfNotEqual:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult != 0);
        break;
    case kOpJumpIfGreaterOrEqual:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult >= 0);
        break;
    case kOpJumpIfGreater:
        ScriptVM_t_ReadOperand74_005E0870(self);
        JumpIf(self, self->compareResult > 0);
        break;

    // Blocks of memory
    case kOpCopyMemory:
        memcpy(RegisterAddress(self, kRegLeft), RegisterAddress(self, kRegResult), Register(self, kRegCount));
        break;
    case kOpCompareMemory:
        self->compareResult =
            CompareMemory(RegisterAddress(self, kRegLeft), RegisterAddress(self, kRegResult), Register(self, kRegCount));
        break;
    }
}
