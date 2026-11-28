//> A Virtual Machine vm-c
//> Types of Values include-stdarg
#include <stdarg.h>
//< Types of Values include-stdarg
//> vm-include-stdio
#include <stdio.h>
//> Strings vm-include-string
#include <string.h>
//< Strings vm-include-string
//> Calls and Functions vm-include-time
#include <time.h>
//< Calls and Functions vm-include-time
#include <stdlib.h>

#include <math.h>

//< vm-include-stdio
#include "common.h"
//> Scanning on Demand vm-include-compiler
#include "compiler.h"
//< Scanning on Demand vm-include-compiler
//> vm-include-debug
#include "debug.h"
//< vm-include-debug
//> Strings vm-include-object-memory
#include "object.h"
#include "memory.h"
//< Strings vm-include-object-memory
#include "vm.h"

VM vm; // [one]
//> Calls and Functions clock-native
static bool clockNative(int argCount, Value* args) {
    Value CPUTimeFormula = NUMBER_VAL((double)clock() / CLOCKS_PER_SEC);// cpu time calculation
    args[-1] = CPUTimeFormula;// storing calculation in VM stack
    return true;// native function calculation executed, returns success bool
}
static bool NativeError(int argCount, Value* args) {// Native Error function testing
    ObjString* errorMessage =copyString("Error Message", strlen("Error Message"));
    args[-1] = OBJ_VAL(errorMessage);
    //returning false to test failed native function
    return false;// tells VM the native fcn failed
}

static bool NativeModulo(int argCount, Value* args) {
 bool input1 = IS_NUMBER(args[0]);// checks if input numbers
 bool input2 = IS_NUMBER(args[1]);
 if (input1 == true && input2 == true){// if both inputs are numbers
    double numb1 = AS_NUMBER(args[0]);// set as numbers
    double numb2 = AS_NUMBER(args[1]);
    if(numb2 == 0){// if second input is 0 retunr error
    ObjString* errorMessage =copyString("second input cannot be 0", strlen("second input cannot be 0"));
     args[-1] = OBJ_VAL(errorMessage);
     return false;
    }
    else{// proceed
    double ModCalculation = fmod(numb1, numb2);// calculates modulus
    args[-1] = NUMBER_VAL(ModCalculation);
    return true;// tells VM the native fcn was a success
    }
 }
 else if(input1 == false || input2 == false){// if the inputs are not numbers, display message and return false
 ObjString* errorMessage =copyString("inputs should be numbers", strlen("inputs should be numbers"));
 args[-1] = OBJ_VAL(errorMessage);
 return false;
 }
}


static bool NativeSqrt(int argCount, Value* args) {
 bool input1 = IS_NUMBER(args[0]);
 if(input1 == true){
 double numb1 = AS_NUMBER(args[0]);// set as number
 if(numb1 < 0){
   ObjString* errorMessage =copyString("input can't be negative", strlen("input can't be negative"));
   args[-1] = OBJ_VAL(errorMessage);
   return false;

 }
 else{
   double sqrtCalculation = sqrt(numb1);
   args[-1] = NUMBER_VAL(sqrtCalculation);
   return true;// tells VM the native fcn was a success
    }

 }

 else if( input1 == false){
  ObjString* errorMessage =copyString("input should be a number", strlen("input should be a number"));
  args[-1] = OBJ_VAL(errorMessage);
  return false;

 }


}
//< Calls and Functions clock-native
//> reset-stack
static void resetStack() {
  //vm.stackTop = vm.stack;
//> Calls and Functions reset-frame-count
    vm.frameCount = 0;
//< Calls and Functions reset-frame-count
//> Closures init-open-upvalues
//< Closures init-open-upvalues

    vm.stackTop = 0;//reset index to 0
    vm.openUpvalues = NULL;// reset pointer that tracks inner function variables from outer function
}
static ObjFunction* getFrameFunct(CallFrame* frame){
// gets the current call frame,its function object and type of that object
// used to check if function is a regular function - ObjFunction - or closure - ObjClosure -
                            ObjType typeOfFunct = objType(frame->function);
                              if(typeOfFunct == OBJ_FUNCTION){// if regular function
                                return (ObjFunction*)frame->function;// return reg function
                              }
                              else if(typeOfFunct == OBJ_CLOSURE){// if closure
    return ((ObjClosure*)frame->function)->function;//return ObjFunction stored inside closure

  }
  else{
    return NULL;

  }

}
//< reset-stack
//> Types of Values runtime-error
static void runtimeError(const char* format, ...) {
  va_list args;
  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);
  fputs("\n", stderr);

/* Types of Values runtime-error < Calls and Functions runtime-error-temp
  size_t instruction = vm.ip - vm.chunk->code - 1;
  int line = vm.chunk->lines[instruction];
*/
/* Calls and Functions runtime-error-temp < Calls and Functions runtime-error-stack
  CallFrame* frame = &vm.frames[vm.frameCount - 1];
  size_t instruction = frame->ip - frame->function->chunk.code - 1;
  int line = frame->function->chunk.lines[instruction];
*/
/* Types of Values runtime-error < Calls and Functions runtime-error-stack
  fprintf(stderr, "[line %d] in script\n", line);
*/
//> Calls and Functions runtime-error-stack
  for (int i = vm.frameCount - 1; i >= 0; i--) {
    CallFrame* frame = &vm.frames[i];
/* Calls and Functions runtime-error-stack < Closures runtime-error-function
    ObjFunction* function = frame->function;
*/
//> Closures runtime-error-function
    ObjFunction* function = getFrameFunct(frame);// reg function or closure
//< Closures runtime-error-function
    size_t instruction = frame->ip - function->chunk.code - 1;
    fprintf(stderr, "[line %d] in ", // [minus]
            getLine(&function->chunk, (int)instruction));
    if (function->name == NULL) {
      fprintf(stderr, "script\n");
    } else {
      fprintf(stderr, "%s()\n", function->name->Chars);
    }
  }

//< Calls and Functions runtime-error-stack
  resetStack();
}
//< Types of Values runtime-error
//> Calls and Functions define-native
static void defineNative(const char* name, NativeFn function, int arityCheck) {
  push(OBJ_VAL(copyString(name, (int)strlen(name))));
  push(OBJ_VAL(newNative(function, arityCheck)));
  tableSet(&vm.globals, OBJ_VAL(AS_STRING(vm.stack[0])), vm.stack[1]);
  pop();
  pop();
}
//< Calls and Functions define-native

void initVM() {
vm.stack = NULL;//no memory allocation
vm.stackCap = 0;
//> call-reset-stack
  resetStack();//stack index at 0
//< call-reset-stack
//> Strings init-objects-root
  vm.objects = NULL;
//< Strings init-objects-root
//> Garbage Collection init-gc-fields
  vm.bytesAllocated = 0;
  vm.nextGC = 1024 * 1024;
//< Garbage Collection init-gc-fields
//> Garbage Collection init-gray-stack

  vm.grayCount = 0;
  vm.grayCapacity = 0;
  vm.grayStack = NULL;
//< Garbage Collection init-gray-stack
//> Global Variables init-globals

  initTable(&vm.globals);
//< Global Variables init-globals
//> Hash Tables init-strings
  initTable(&vm.strings);
//< Hash Tables init-strings
//> Methods and Initializers init-init-string

//> null-init-string
  vm.initString = NULL;
//< null-init-string
  vm.initString = copyString("init", 4);
//< Methods and Initializers init-init-string
//> Calls and Functions define-native-clock

  defineNative("clock", clockNative, 0);// now only accepts 0 arguments, before no check
  defineNative("modulo", NativeModulo, 2);
  defineNative("sqrt", NativeSqrt, 1);


//< Calls and Functions define-native-clock
}

void freeVM() {
//> Global Variables free-globals
  freeTable(&vm.globals);
//< Global Variables free-globals
//> Hash Tables free-strings
  freeTable(&vm.strings);
//< Hash Tables free-strings
//> Methods and Initializers clear-init-string
  vm.initString = NULL;
//< Methods and Initializers clear-init-string
//> Strings call-free-objects
  freeObjects();
//< Strings call-free-objects
  FREE_ARRAY(Value, vm.stack, vm.stackCap);
}
//> push
void push(Value value) {
   if(vm.stackCap <= vm.stackTop){
        int oldCap = vm.stackCap;
        int newCap = GROW_CAPACITY(oldCap);
   //if stack full, increase cap for new value
             //printf("Growing stack: old capacity=%d, stackTop=%d\n",vm.stackCap, vm.stackTop);
          //printf("Before growth: stack=%p\n", (void*)vm.stack);
          ptrdiff_t frameOffsets[FRAMES_MAX];

          for (int i = 0; i < vm.frameCount; i++) {
              frameOffsets[i] = vm.frames[i].slots - vm.stack;
          }
          int upvalueCount = 0;

          for (ObjUpvalue* upvalue = vm.openUpvalues;
               upvalue != NULL;
               upvalue = upvalue->next) {
              upvalueCount++;
          }

          ptrdiff_t* upvalueOffsets = NULL;

          if (upvalueCount > 0) {
              upvalueOffsets = malloc(sizeof(ptrdiff_t) * upvalueCount);

              if (upvalueOffsets == NULL) {
                  fprintf(stderr, "Not enough memory to grow stack.\n");
                  exit(1);
              }

              int i = 0;
              for (ObjUpvalue* upvalue = vm.openUpvalues;
                   upvalue != NULL;
                   upvalue = upvalue->next) {
                  upvalueOffsets[i++] = upvalue->location - vm.stack;
              }
          }
          vm.stack = GROW_ARRAY(Value, vm.stack, oldCap, newCap);
          vm.stackCap = newCap;//updated to new stack cap, from older cap to new cap
          for (int i = 0; i < vm.frameCount; i++) {
              vm.frames[i].slots = vm.stack + frameOffsets[i];
          }
          int i = 0;

          for (ObjUpvalue* upvalue = vm.openUpvalues;
               upvalue != NULL;
               upvalue = upvalue->next) {
               //printf("Restoring upvalue: offset=%td\n", upvalueOffsets[i]);
              upvalue->location = vm.stack + upvalueOffsets[i++];

          }

          free(upvalueOffsets);
      }
      vm.stack[vm.stackTop] = value;
      vm.stackTop++;
}
//< push
//> pop
Value pop() {
  int poppedVar = --vm.stackTop;//decrease stacktop to pop value
  return vm.stack[poppedVar];//returns index after popped value
}
//< pop
//> Types of Values peek
static Value peek(int distance) {
  return vm.stack[vm.stackTop -1 - distance];
}
//< Types of Values peek
/* Calls and Functions call < Closures call-signature
static bool call(ObjFunction* function, int argCount) {
*/
//> Calls and Functions call
//> Closures call-signature
static bool call(Obj* functionObj, ObjFunction* function, int argCount) {
//made changes regarding closures
//< Closures call-signature
/* Calls and Functions check-arity < Closures check-arity
  if (argCount != function->arity) {
    runtimeError("Expected %d arguments but got %d.",
        function->arity, argCount);
*/
//> Closures check-arity
  if (argCount != function->arity) {
    runtimeError("Expected %d arguments but got %d.",
        function->arity, argCount);
//< Closures check-arity
//> check-arity
    return false;
  }

//< check-arity
//> check-overflow
  if (vm.frameCount == FRAMES_MAX) {
    runtimeError("Stack overflow.");
    return false;
  }

//< check-overflow
  CallFrame* frame = &vm.frames[vm.frameCount++];
/* Calls and Functions call < Closures call-init-closure
  frame->function = function;
  frame->ip = function->chunk.code;
*/
//> Closures call-init-closure
  frame->function = functionObj;
  frame->ip = function->chunk.code;
//< Closures call-init-closure
  frame->slots = vm.stack + vm.stackTop - argCount - 1;//add vm.stack since stacktop is int
  return true;
}
static bool callValue(Value callee, int argCount);
//< Calls and Functions call
//> Calls and Functions call-value
static bool callValue(Value callee, int argCount) {
  if (IS_OBJ(callee)) {
    switch (OBJ_TYPE(callee)) {
//> Methods and Initializers call-bound-method
      case OBJ_BOUND_METHOD: {
        ObjBoundMethod* bound = AS_BOUND_METHOD(callee);
//> store-receiver
        vm.stack[vm.stackTop-argCount - 1] = bound->receiver;
//< store-receiver
        return callValue(OBJ_VAL(bound->method), argCount);
      }
//< Methods and Initializers call-bound-method
//> Classes and Instances call-class
      case OBJ_CLASS: {
        ObjClass* klass = AS_CLASS(callee);
        vm.stack[vm.stackTop-argCount - 1] = OBJ_VAL(newInstance(klass));
//> Methods and Initializers call-init
        Value initializer;
        if (tableGet(&klass->methods, OBJ_VAL(vm.initString),
                     &initializer)) {
          return callValue(initializer, argCount);
//> no-init-arity-error
        } else if (argCount != 0) {
          runtimeError("Expected 0 arguments but got %d.",
                       argCount);
          return false;
//< no-init-arity-error
        }
//< Methods and Initializers call-init
        return true;
      }
//< Classes and Instances call-class
//> Closures call-value-closure
      case OBJ_CLOSURE:// passes closure object and function stored in closure to call()
        return call((Obj*)AS_CLOSURE(callee), AS_CLOSURE(callee)->function, argCount);

      case OBJ_FUNCTION:// passes function object to call()
        return call((Obj*)AS_FUNCTION(callee), AS_FUNCTION(callee), argCount);


//< Closures call-value-closure
/* Calls and Functions call-value < Closures call-value-closure
      case OBJ_FUNCTION: // [switch]
        return call(AS_FUNCTION(callee), argCount);
*/
//> call-native
      case OBJ_NATIVE: {
        NativeFn native = AS_NATIVE(callee);
        int fcncalledFromVM = -argCount - 1;// native fcn offset location
        int nativeObject = ((ObjNative*)AS_OBJ(vm.stack[vm.stackTop + fcncalledFromVM]))->arity;// expected number of args
        if(nativeObject == argCount){// if number of args passed and the number of args expected are the same execute native fcn
            bool result = native(argCount, (vm.stack + vm.stackTop) - argCount);// execution of native fcn, tells success or fail of such execution due to error
            if(result == true){// if execution succeeded with no errors
            //- using first arg position passed by native fcn
            vm.stackTop -= argCount;//removes args
            return true;
            }
            else if(result == false){// if error, display runntime error
                Value NFerrorMessage = vm.stack[vm.stackTop + fcncalledFromVM];
                runtimeError("%s", AS_STRING(NFerrorMessage)->Chars);
                return false;
            }

        }
        else{//else error if args expected and args passed are not the same
            runtimeError("clox received %d number of arguments, clox expects %d number of arguments",argCount, nativeObject);
            return false;

        }
      }
//< call-native
      default:
        break; // Non-callable object type.
    }
  }
  runtimeError("Can only call functions and classes.");
  return false;
}
//< Calls and Functions call-value
//> Methods and Initializers invoke-from-class
static bool invokeFromClass(ObjClass* klass, ObjString* name,
                            int argCount) {
  Value method;
  if (!tableGet(&klass->methods, OBJ_VAL(name), &method)) {
    runtimeError("Undefined property '%s'.", name->Chars);
    return false;
  }
  return callValue(method, argCount);
}
//< Methods and Initializers invoke-from-class
//> Methods and Initializers invoke
static bool invoke(ObjString* name, int argCount) {
  Value receiver = peek(argCount);
//> invoke-check-type

  if (!IS_INSTANCE(receiver)) {
    runtimeError("Only instances have methods.");
    return false;
  }

//< invoke-check-type
  ObjInstance* instance = AS_INSTANCE(receiver);
//> invoke-field

  Value value;
  if (tableGet(&instance->fields,OBJ_VAL(name), &value)) {
    vm.stack[vm.stackTop-argCount - 1] = value;
    return callValue(value, argCount);
  }

//< invoke-field
  return invokeFromClass(instance->klass, name, argCount);
}
//< Methods and Initializers invoke
//> Methods and Initializers bind-method
static bool bindMethod(ObjClass* klass, ObjString* name) {
  Value method;
  if (!tableGet(&klass->methods, OBJ_VAL(name), &method)) {
    runtimeError("Undefined property '%s'.", name->Chars);
    return false;
  }

  ObjBoundMethod* bound = newBoundMethod(peek(0),
                                         AS_OBJ(method));// objfunction or objclosure
  pop();
  push(OBJ_VAL(bound));
  return true;
}
//< Methods and Initializers bind-method
//> Closures capture-upvalue
static ObjUpvalue* captureUpvalue(Value* local) {
//> look-for-existing-upvalue
  ObjUpvalue* prevUpvalue = NULL;
  ObjUpvalue* upvalue = vm.openUpvalues;
  while (upvalue != NULL && upvalue->location > local) {
    prevUpvalue = upvalue;
    upvalue = upvalue->next;
  }

  if (upvalue != NULL && upvalue->location == local) {
    return upvalue;
  }

//< look-for-existing-upvalue
  ObjUpvalue* createdUpvalue = newUpvalue(local);
//> insert-upvalue-in-list
  createdUpvalue->next = upvalue;

  if (prevUpvalue == NULL) {
    vm.openUpvalues = createdUpvalue;
  } else {
    prevUpvalue->next = createdUpvalue;
  }

//< insert-upvalue-in-list
  return createdUpvalue;
}
//< Closures capture-upvalue
//> Closures close-upvalues
static void closeUpvalues(Value* last) {
  while (vm.openUpvalues != NULL &&
         vm.openUpvalues->location >= last) {
    ObjUpvalue* upvalue = vm.openUpvalues;
    upvalue->closed = *upvalue->location;
    upvalue->location = &upvalue->closed;
    vm.openUpvalues = upvalue->next;
  }
}
//< Closures close-upvalues
//> Methods and Initializers define-method
static void defineMethod(ObjString* name) {
  Value method = peek(0);
  ObjClass* klass = AS_CLASS(peek(1));
  tableSet(&klass->methods, OBJ_VAL(name), method);
  pop();
}
//< Methods and Initializers define-method
//> Types of Values is-falsey
static bool isFalsey(Value value) {
  return IS_NIL(value) || (IS_BOOL(value) && !AS_BOOL(value));
}
//< Types of Values is-falsey
//> Strings concatenate
static void concatenate() {
/* Strings concatenate < Garbage Collection concatenate-peek
  ObjString* b = AS_STRING(pop());
  ObjString* a = AS_STRING(pop());
*/
//> Garbage Collection concatenate-peek
  ObjString* b = AS_STRING(peek(0));
  ObjString* a = AS_STRING(peek(1));
//< Garbage Collection concatenate-peek

  int length = a->length + b->length;
  int totalLength = length + 1;
  char* charact = ALLOCATE(char, totalLength);// allcates memory for strings and null
  //ObjString* newString = makeString(length);  //new string obj and allocate memory
  //copy first string
  memcpy(charact, a->Chars, a->length);
  //copy second string
  memcpy(charact + a->length, b->Chars, b->length);
  //Char[length] = '\0';
  charact[length] = '\0';// null terminator
    //true = new string obj owns allocated memory
  ObjString* newString = makeString(true, charact, length);// new string object
  //ObjString* result = takeString(Char, length);
//> Garbage Collection concatenate-pop
  pop();
  pop();
//< Garbage Collection concatenate-pop
  push(OBJ_VAL(newString));
}
//< Strings concatenate
//> run
static InterpretResult run() {
//> Calls and Functions run
  CallFrame* frame = &vm.frames[vm.frameCount - 1];
  register uint8_t* ip = frame->ip;// local ip variable

/* A Virtual Machine run < Calls and Functions run
#define READ_BYTE() (*vm.ip++)
*/
//#define READ_BYTE() (*frame->ip++)

#define READ_BYTE() (*ip++)//change bc local var

/* A Virtual Machine read-constant < Calls and Functions run
#define READ_CONSTANT() (vm.chunk->constants.values[READ_BYTE()])
*/

/* Jumping Back and Forth read-short < Calls and Functions run
#define READ_SHORT() \
    (vm.ip += 2, (uint16_t)((vm.ip[-2] << 8) | vm.ip[-1]))
*/
#define READ_SHORT() \
    (ip += 2, \
    (uint16_t)((ip[-2] << 8) | ip[-1]))

/* Calls and Functions run < Closures read-constant
#define READ_CONSTANT() \
    (frame->function->chunk.constants.values[READ_BYTE()])
*/
//> Closures read-constant
#define READ_CONSTANT() \
    (getFrameFunct(frame)->chunk.constants.values[READ_BYTE()])// objfunction or function inside closure
//< Closures read-constant

//< Calls and Functions run
//> Global Variables read-string
#define READ_STRING() AS_STRING(READ_CONSTANT())
//< Global Variables read-string
/* A Virtual Machine binary-op < Types of Values binary-op
#define BINARY_OP(op) \
    do { \
      double b = pop(); \
      double a = pop(); \
      push(a op b); \
    } while (false)
*/
//> Types of Values binary-op
#define BINARY_OP(valueType, op) \
    do { \
      if (!IS_NUMBER(peek(0)) || !IS_NUMBER(peek(1))) { \
        frame->ip = ip; /*saves position even before binary op error*/\
        runtimeError("Operands must be numbers."); \
        return INTERPRET_RUNTIME_ERROR; \
      } \
      double b = AS_NUMBER(pop()); \
      double a = AS_NUMBER(pop()); \
      push(valueType(a op b)); \
    } while (false)
//< Types of Values binary-op

  for (;;) {
//> trace-execution
#ifdef DEBUG_TRACE_EXECUTION
//> trace-stack
    printf("          ");
    for (Value* slot = vm.stack; slot < vm.stack + vm.stackTop; slot++) {
      printf("[ ");
      printValue(*slot);
      printf(" ]");
    }
    printf("\n");
//< trace-stack
/* A Virtual Machine trace-execution < Calls and Functions trace-execution
    disassembleInstruction(vm.chunk,
                           (int)(vm.ip - vm.chunk->code));
*/
/* Calls and Functions trace-execution < Closures disassemble-instruction
    disassembleInstruction(&frame->function->chunk,
        (int)(frame->ip - frame->function->chunk.code));
*/
//> Closures disassemble-instruction
    disassembleInstruction(&getFrameFunct(frame)->chunk,
        (int)(ip - getFrameFunct(frame)->chunk.code));
//< Closures disassemble-instruction
#endif

//< trace-execution
    uint8_t instruction;
    switch (instruction = READ_BYTE()) {
//> op-constant
      case OP_CONSTANT: {
        Value constant = READ_CONSTANT();
/* A Virtual Machine op-constant < A Virtual Machine push-constant
        printValue(constant);
        printf("\n");
*/
//> push-constant
        push(constant);
//< push-constant
        break;
      }
      case OP_CONSTANT_LONG: {
          uint32_t index = READ_BYTE() | (uint32_t)READ_BYTE() << 8 | (uint32_t)READ_BYTE() << 16;//reads next byte and advances pointer by 8 bits and 16
          Value constant = getFrameFunct(frame)->chunk.constants.values[index];//access to constant from index -----objfunction or function inside closure
          push(constant);
          break;
      }
//< op-constant
//> Types of Values interpret-literals
      case OP_NIL: push(NIL_VAL); break;
      case OP_TRUE: push(BOOL_VAL(true)); break;
      case OP_FALSE: push(BOOL_VAL(false)); break;
//< Types of Values interpret-literals
//> Global Variables interpret-pop
      case OP_POP: pop(); break;
//< Global Variables interpret-pop
//> Local Variables interpret-get-local
      case OP_GET_LOCAL: {
        uint8_t slot = READ_BYTE();
/* Local Variables interpret-get-local < Calls and Functions push-local
        push(vm.stack[slot]); // [slot]
*/
//> Calls and Functions push-local
        push(frame->slots[slot]);
//< Calls and Functions push-local
        break;
      }
//< Local Variables interpret-get-local
//> Local Variables interpret-set-local
      case OP_SET_LOCAL: {
        uint8_t slot = READ_BYTE();
/* Local Variables interpret-set-local < Calls and Functions set-local
        vm.stack[slot] = peek(0);
*/
//> Calls and Functions set-local
        frame->slots[slot] = peek(0);
//< Calls and Functions set-local
        break;
      }

      case OP_GET_LOCAL_LONG : {// get variable
      // indexPosition = where local var value is stored on vm stack
        int indexPosition = READ_BYTE();// reads one byte - 0-255 numbers
        indexPosition = (indexPosition * 256)+ READ_BYTE();// reads 2 byte
        //2 bytes combined to calculate local var stack position greater than 255
        push(frame->slots[indexPosition]);// gets local value and pushes to stack
        break;

      }

      case OP_SET_LOCAL_LONG : {// set variable
      // indexPosition = where local var value is stored on vm stack
        int indexPosition = READ_BYTE();// reads one byte - 0-255 numbers
        indexPosition = (indexPosition * 256)+ READ_BYTE();// reads 2 byte
         //2 bytes combined to calculate local var stack position greater than 255
        frame->slots[indexPosition] = peek(0);// assigns new value to local var on stack
        break;

      }
//< Local Variables interpret-set-local
//> Global Variables interpret-get-global
      case OP_GET_GLOBAL: {
        ObjString* name = READ_STRING();
        Value value;
        if (!tableGet(&vm.globals, OBJ_VAL(name), &value)) {
          frame->ip = ip;// save the current pointer position when error;
          runtimeError("Undefined variable '%s'.", name->Chars);
          return INTERPRET_RUNTIME_ERROR;
        }
        push(value);
        break;
      }
//< Global Variables interpret-get-global
//> Global Variables interpret-define-global
      case OP_DEFINE_GLOBAL: {
        ObjString* name = READ_STRING();
        tableSet(&vm.globals, OBJ_VAL(name), peek(0));
        pop();
        break;
      }
//< Global Variables interpret-define-global
//> Global Variables interpret-set-global
      case OP_SET_GLOBAL: {
        ObjString* name = READ_STRING();
        if (tableSet(&vm.globals, OBJ_VAL(name), peek(0))) {
          tableDelete(&vm.globals, OBJ_VAL(name)); // [delete]
          frame->ip = ip;
          runtimeError("Undefined variable '%s'.", name->Chars);
          return INTERPRET_RUNTIME_ERROR;
        }
        break;
      }
//< Global Variables interpret-set-global
//> Closures interpret-get-upvalue
      case OP_GET_UPVALUE: {
        uint8_t slot = READ_BYTE();
        push(*((ObjClosure*)frame->function)->upvalues[slot]->location);
        break;
      }
//< Closures interpret-get-upvalue
//> Closures interpret-set-upvalue
      case OP_SET_UPVALUE: {
        uint8_t slot = READ_BYTE();
        *((ObjClosure*)frame->function)->upvalues[slot]->location = peek(0);
        break;
      }
//< Closures interpret-set-upvalue
//> Classes and Instances interpret-get-property
      case OP_GET_PROPERTY: {
//> get-not-instance
        if (!IS_INSTANCE(peek(0))) {
            frame->ip = ip;//save position when error
          runtimeError("Only instances have properties.");
          return INTERPRET_RUNTIME_ERROR;
        }

//< get-not-instance
        ObjInstance* instance = AS_INSTANCE(peek(0));
        ObjString* name = READ_STRING();
        
        Value value;
        if (tableGet(&instance->fields, OBJ_VAL(name), &value)) {
          pop(); // Instance.
          push(value);
          break;
        }
//> get-undefined

//< get-undefined
/* Classes and Instances get-undefined < Methods and Initializers get-method
        runtimeError("Undefined property '%s'.", name->Chars);
        return INTERPRET_RUNTIME_ERROR;
*/
//> Methods and Initializers get-method
        frame->ip = ip;// for error
        if (!bindMethod(instance->klass, name)) {
          return INTERPRET_RUNTIME_ERROR;
        }
        break;
//< Methods and Initializers get-method
      }
//< Classes and Instances interpret-get-property
//> Classes and Instances interpret-set-property
      case OP_SET_PROPERTY: {
//> set-not-instance
        if (!IS_INSTANCE(peek(1))) {
          frame-> ip = ip;// if not instance report error, so save position for error
          runtimeError("Only instances have fields.");
          return INTERPRET_RUNTIME_ERROR;
        }

//< set-not-instance
        ObjInstance* instance = AS_INSTANCE(peek(1));
        tableSet(&instance->fields, OBJ_VAL(READ_STRING()), peek(0));
        Value value = pop();
        pop();
        push(value);
        break;
      }
//< Classes and Instances interpret-set-property
//> Superclasses interpret-get-super
      case OP_GET_SUPER: {
        ObjString* name = READ_STRING();
        ObjClass* superclass = AS_CLASS(pop());

        frame->ip = ip; //position saved before knowing if superclass method does not exist and has error.
        
        if (!bindMethod(superclass, name)) {
          return INTERPRET_RUNTIME_ERROR;
        }
        break;
      }
//< Superclasses interpret-get-super
//> Types of Values interpret-equal
      case OP_EQUAL: {
        Value b = pop();
        Value a = pop();
        push(BOOL_VAL(valuesEqual(a, b)));
        break;
      }
//< Types of Values interpret-equal
//> Types of Values interpret-comparison
      case OP_GREATER:  BINARY_OP(BOOL_VAL, >); break;
      case OP_LESS:     BINARY_OP(BOOL_VAL, <); break;
//< Types of Values interpret-comparison
/* A Virtual Machine op-binary < Types of Values op-arithmetic
      case OP_ADD:      BINARY_OP(+); break;
      case OP_SUBTRACT: BINARY_OP(-); break;
      case OP_MULTIPLY: BINARY_OP(*); break;
      case OP_DIVIDE:   BINARY_OP(/); break;
*/
/* A Virtual Machine op-negate < Types of Values op-negate
      case OP_NEGATE:   push(-pop()); break;
*/
/* Types of Values op-arithmetic < Strings add-strings
      case OP_ADD:      BINARY_OP(NUMBER_VAL, +); break;
*/
//> Strings add-strings
      case OP_ADD: {
        if (IS_STRING(peek(0)) && IS_STRING(peek(1))) {
          concatenate();
        } else if (IS_NUMBER(peek(0)) && IS_NUMBER(peek(1))) {
          double b = AS_NUMBER(pop());
          double a = AS_NUMBER(pop());
          push(NUMBER_VAL(a + b));
        } else {
          frame->ip = ip;// saves position before add error
          runtimeError("Operands must be two numbers or two strings.");
          return INTERPRET_RUNTIME_ERROR;
        }
        break;
      }
//< Strings add-strings
//> Types of Values op-arithmetic
      case OP_SUBTRACT: BINARY_OP(NUMBER_VAL, -); break;
      case OP_MULTIPLY: BINARY_OP(NUMBER_VAL, *); break;
      case OP_DIVIDE:   BINARY_OP(NUMBER_VAL, /); break;
//< Types of Values op-arithmetic
//> Types of Values op-not
      case OP_NOT:
        push(BOOL_VAL(isFalsey(pop())));
        break;
//< Types of Values op-not
//> Types of Values op-negate
      case OP_NEGATE:
        if (!IS_NUMBER(peek(0))) {
          frame->ip = ip;// saves position even if negation error
          runtimeError("Operand must be a number.");
          return INTERPRET_RUNTIME_ERROR;
        }
        //push(NUMBER_VAL(-AS_NUMBER(pop())));
        int stackTopIndex = vm.stackTop -1;//accesses value from top of stack
        vm.stack[stackTopIndex] = NUMBER_VAL(-AS_NUMBER(vm.stack[stackTopIndex]));//negates number

        break;
//< Types of Values op-negate
//> Global Variables interpret-print
      case OP_PRINT: {
        printValue(pop());
        printf("\n");
        break;
      }
//< Global Variables interpret-print
//> Jumping Back and Forth op-jump
      case OP_JUMP: {
        uint16_t offset = READ_SHORT();
/* Jumping Back and Forth op-jump < Calls and Functions jump
        vm.ip += offset;
*/
//> Calls and Functions jump
        ip += offset;
//< Calls and Functions jump
        break;
      }
//< Jumping Back and Forth op-jump
//> Jumping Back and Forth op-jump-if-false
      case OP_JUMP_IF_FALSE: {
        uint16_t offset = READ_SHORT();
/* Jumping Back and Forth op-jump-if-false < Calls and Functions jump-if-false
        if (isFalsey(peek(0))) vm.ip += offset;
*/
//> Calls and Functions jump-if-false
        if (isFalsey(peek(0))) ip += offset;
//< Calls and Functions jump-if-false
        break;
      }
//< Jumping Back and Forth op-jump-if-false
//> Jumping Back and Forth op-loop
      case OP_LOOP: {
        uint16_t offset = READ_SHORT();
/* Jumping Back and Forth op-loop < Calls and Functions loop
        vm.ip -= offset;
*/
//> Calls and Functions loop
        ip -= offset;
//< Calls and Functions loop
        break;
      }
//< Jumping Back and Forth op-loop
//> Calls and Functions interpret-call
      case OP_CALL: {
        int argCount = READ_BYTE();
        //ip used to tell interpreter which code to execute next
        frame->ip = ip;// save recent original pointer position of fcn before execution to then resume next code
        if (!callValue(peek(argCount), argCount)) {
          return INTERPRET_RUNTIME_ERROR;
        }
//> update-frame-after-call
        frame = &vm.frames[vm.frameCount - 1];
        ip = frame->ip; //gets recent pointer position before execution from called fcn to then execute the code inside that fcn
//< update-frame-after-call
        break;
      }
//< Calls and Functions interpret-call
//> Methods and Initializers interpret-invoke
      case OP_INVOKE: {
        ObjString* method = READ_STRING();
        int argCount = READ_BYTE();
        frame->ip = ip;//same thing
        if (!invoke(method, argCount)) {
          return INTERPRET_RUNTIME_ERROR;
        }
        frame = &vm.frames[vm.frameCount - 1];
        ip = frame->ip;// same thing
        break;
      }
//< Methods and Initializers interpret-invoke
//> Superclasses interpret-super-invoke
      case OP_SUPER_INVOKE: {
        ObjString* method = READ_STRING();
        int argCount = READ_BYTE();
        ObjClass* superclass = AS_CLASS(pop());

        frame->ip = ip; // same thing but for super class method
        if (!invokeFromClass(superclass, method, argCount)) {
          return INTERPRET_RUNTIME_ERROR;
        }
        frame = &vm.frames[vm.frameCount - 1];
        ip = frame->ip;// same thing but for super class method
        break;
      }
//< Superclasses interpret-super-invoke
//> Closures interpret-closure
      case OP_CLOSURE: {
        ObjFunction* function = AS_FUNCTION(READ_CONSTANT());
        ObjClosure* closure = newClosure(function);
        push(OBJ_VAL(closure));
//> interpret-capture-upvalues
        for (int i = 0; i < closure->upvalueCount; i++) {
          uint8_t isLocal = READ_BYTE();
          int index = READ_BYTE();
          index = (index * 256) + READ_BYTE();
          if (isLocal) {
            closure->upvalues[i] =
                captureUpvalue(frame->slots + index);
          } else {
            closure->upvalues[i] = ((ObjClosure*)frame->function)->upvalues[index];
          }
        }
//< interpret-capture-upvalues
        break;
      }
//< Closures interpret-closure
//> Closures interpret-close-upvalue
      case OP_CLOSE_UPVALUE:
        closeUpvalues(vm.stack + vm.stackTop - 1);
        pop();
        break;
//< Closures interpret-close-upvalue
      case OP_RETURN: {
/* A Virtual Machine print-return < Global Variables op-return
        printValue(pop());
        printf("\n");
*/
/* Global Variables op-return < Calls and Functions interpret-return
        // Exit interpreter.
*/
/* A Virtual Machine run < Calls and Functions interpret-return
        return INTERPRET_OK;
*/
//> Calls and Functions interpret-return
        Value result = pop();
//> Closures return-close-upvalues
        closeUpvalues(frame->slots);
//< Closures return-close-upvalues
        vm.frameCount--;
        if (vm.frameCount == 0) {
          pop();
          return INTERPRET_OK;
        }

        vm.stackTop = (int)(frame->slots - vm.stack);
        push(result);
        frame = &vm.frames[vm.frameCount - 1];
        ip = frame -> ip; // get saved position from og fcn after called fcn execution to then execute next code
        break;
//< Calls and Functions interpret-return
      }
//> Classes and Instances interpret-class
      case OP_CLASS:
        push(OBJ_VAL(newClass(READ_STRING())));
        break;
//< Classes and Instances interpret-class
//> Superclasses interpret-inherit
      case OP_INHERIT: {
        Value superclass = peek(1);
//> inherit-non-class
        if (!IS_CLASS(superclass)) {
          frame->ip = ip;//save position even before inherit error
          runtimeError("Superclass must be a class.");
          return INTERPRET_RUNTIME_ERROR;
        }

//< inherit-non-class
        ObjClass* subclass = AS_CLASS(peek(0));
        tableAddAll(&AS_CLASS(superclass)->methods,
                    &subclass->methods);
        pop(); // Subclass.
        break;
      }
//< Superclasses interpret-inherit
//> Methods and Initializers interpret-method
      case OP_METHOD:
        defineMethod(READ_STRING());
        break;
//< Methods and Initializers interpret-method
    }
  }

#undef READ_BYTE
//> Jumping Back and Forth undef-read-short
#undef READ_SHORT
//< Jumping Back and Forth undef-read-short
//> undef-read-constant
#undef READ_CONSTANT
//< undef-read-constant
//> Global Variables undef-read-string
#undef READ_STRING
//< Global Variables undef-read-string
//> undef-binary-op
#undef BINARY_OP
//< undef-binary-op
}
//< run
//> omit
void hack(bool b) {
  // Hack to avoid unused function error. run() is not used in the
  // scanning chapter.
  run();
  if (b) hack(false);
}
//< omit
//> interpret
/* A Virtual Machine interpret < Scanning on Demand vm-interpret-c
InterpretResult interpret(Chunk* chunk) {
  vm.chunk = chunk;
  vm.ip = vm.chunk->code;
  return run();
*/
//> Scanning on Demand vm-interpret-c
InterpretResult interpret(const char* source) {
/* Scanning on Demand vm-interpret-c < Compiling Expressions interpret-chunk
  compile(source);
  return INTERPRET_OK;
*/
/* Compiling Expressions interpret-chunk < Calls and Functions interpret-stub
  Chunk chunk;
  initChunk(&chunk);

  if (!compile(source, &chunk)) {
    freeChunk(&chunk);
    return INTERPRET_COMPILE_ERROR;
  }

  vm.chunk = &chunk;
  vm.ip = vm.chunk->code;
*/
//> Calls and Functions interpret-stub
  ObjFunction* function = compile(source);
  if (function == NULL) return INTERPRET_COMPILE_ERROR;

  push(OBJ_VAL(function));
//< Calls and Functions interpret-stub
/* Calls and Functions interpret-stub < Calls and Functions interpret
  CallFrame* frame = &vm.frames[vm.frameCount++];
  frame->function = function;
  frame->ip = function->chunk.code;
  frame->slots = vm.stack;
*/
/* Calls and Functions interpret < Closures interpret
  call(function, 0);
*/
//> Closures interpret
  //ObjClosure* closure = newClosure(function);
  //pop();
  //push(OBJ_VAL(closure));
  //call((Obj*)closure, closure->function, 0);

  call((Obj*)function, function, 0);// using objFunction directly
//< Closures interpret
//< Scanning on Demand vm-interpret-c
//> Compiling Expressions interpret-chunk

/* Compiling Expressions interpret-chunk < Calls and Functions end-interpret
  InterpretResult result = run();

  freeChunk(&chunk);
  return result;
*/
//> Calls and Functions end-interpret
  return run();
//< Calls and Functions end-interpret
//< Compiling Expressions interpret-chunk
}
//< interpret