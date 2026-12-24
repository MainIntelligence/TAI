#pragma once
#include "typing.h"
/*****************************************************************
IMPORTANT: UPDATE THESE TO REFLECT NUMBER OF OPCODES FOR EACH TYPE
******************************************************************/

//Note you need "static_cast<op_t>" on OC to bypass strong typing
//Code is a sequence of 2 byte op_t words: each opcode is one word, followed by
//  its operands, one word each (jump offsets are 2 bytes, counted in words
//  from the word after the operand)

//GIVES NUMERICAL VALUES FOR OUR OPCODES
enum class OC : op_t {
  //PROCESSING CONTROLS
  NOP = 0,   //ADVANCE INSTRUCTION POINTER
  QUIT,      //STOP EXECUTION LOOP
  
  END_PROCESSING, //******************************************************
  
  //STACK MANAGEMENT
  PUSH = END_PROCESSING,  //PLACE VALUE ON CALL STACK, DECREASE STACK POINTER
  PUSHV,     //PUT A LITERAL VALUE ONTO THE STACK (1 WORD OPERAND)
  PUSHL,     //PUT A LONG LITERAL ONTO THE STACK (8 BYTES = 4 WORD OPERAND)
  PUSHD,     //PUSH THE ADDRESS OF DATA IN THE CODE: N, THEN N WORDS OF DATA (SKIPPED)
  POP,       //REMOVE STACK TOP VALUE INTO REGISTER, INCREASE STACK POINTER
  DUP,       //PUSH A COPY OF THE STACK TOP
  
  END_STACK,//************************************************
  
  //CONTROL FLOW
  JMPF = END_STACK,   //8-16 BYTE LOCAL INSTRUCTION JUMP (FORWARD AND BACK)
  JMPB,
  
  JCCF, //POP, JUMP IF 0
  JCCB,
  JCTF, //POP, JUMP IF NOT 0
  JCTB,
  
  //COMPARE AND JUMP: POP B, POP A, JUMP IF A OP B (same order forward and back)
  JEQF, JNEF, JLTF, JGEF, JGTF, JLEF,
  JEQB, JNEB, JLTB, JGEB, JGTB, JLEB,
  //COMPARE WITH AN IMMEDIATE AND JUMP: OPERANDS N, OFFSET. POP A, JUMP IF A OP N
  JEQVF, JNEVF, JLTVF, JGEVF, JGTVF, JLEVF,
  JEQVB, JNEVB, JLTVB, JGEVB, JGTVB, JLEVB,
  //COMPARE A FUNCTION LOCAL WITH AN IMMEDIATE AND JUMP: OPERANDS LOCAL, N, OFFSET (loop conditions)
  JEQLVF, JNELVF, JLTLVF, JGELVF, JGTLVF, JLELVF,
  JEQLVB, JNELVB, JLTLVB, JGELVB, JGTLVB, JLELVB,
  
  CALL, //CALLS A FUNCTION, DESCEND CONTROL TO NEW STACK FRAME
  RET,  //LEAVE FUNCTION, ASCEND TO PREVIOUS STACK FRAME
  
  END_CONTROL, //*********************************************************
  
  //DATA MOVEMENT
  MOV = END_CONTROL, //COPY ITEMS OVER LOCAL STACK: MOV A B copies B into A (1 = top)
  SWAP,  //SWAP TWO ITEMS IN LOCAL STACK: SWAP A B (1 = top)
  
  //MOVE ITEMS FROM MEMORY TO LOCAL STACK
  LOADF, //Frame locals
  LOADL, //Function locals
  
  //MOVE FROM LOCAL STACK TO MEMORY LOCATION (LOCALS)
  STOF, //Frame locals
  STOL, //Function locals
  
  //ADD/SUBTRACT 1 IN PLACE (++ and --)
  INCF, //Frame locals
  DECF,
  INCL, //Function locals
  DECL,
  
  //POP A VALUE AND ADD/SUBTRACT IT IN PLACE (x += v, x -= v)
  ADDTOF, //Frame locals
  SUBTOF,
  ADDTOL, //Function locals
  SUBTOL,
  //ADD/SUBTRACT FUNCTION LOCAL OPERAND 2 IN PLACE (x += i)
  ADDLTOF, //Frame locals
  SUBLTOF,
  ADDLTOL, //Function locals
  SUBLTOL,
  
  //PUSH THE ADDRESS OF AN OBJECT (arrays, &x)
  ADDRF, //Frame locals
  ADDRL, //Function locals
  
  //ELEMENTS OF AN ARRAY OBJECT (a[i]): OPERAND IS THE ARRAY, ITS TYPE GIVES THE ELEMENT SIZE
  LOADXF, //pop index, push the element (Frame locals)
  LOADXL, //  (Function locals)
  STOXF,  //pop value, pop index, store the value in the element
  STOXL,
  //THE SAME WITH THE INDEX IN FUNCTION LOCAL OPERAND 2 (a[i]: nothing popped for the index)
  LOADXFI,
  LOADXLI,
  STOXFI,
  STOXLI,
  
  //THROUGH A POINTER: OPERAND IS THE TYPE CODE OF WHAT'S POINTED TO (bits 0-5)
  //  AND A BYTE OFFSET TO ADD TO THE ADDRESS (bits 6-15, see MEMOP_SHIFT)
  LOADP, //pop address, push the value there
  STOP,  //pop value, pop address, store the value there
  INCP,  //pop address, add 1 to the value there (x[i]++, p->n++)
  DECP,  //pop address, subtract 1 from the value there
  LOADPF, //push the value at the pointer in frame object OPERAND 1 (OPERAND 2 like LOADP: p->x)
  LOADPL, //  the pointer is in function local OPERAND 1
  
  COPY,  //pop source address, pop destination address, copy OPERAND bytes (structs)
  
  //SET EVERY BYTE OF AN OBJECT TO 0 (arrays)
  ZEROF, //Frame locals
  ZEROL, //Function locals
  
  END_DATA, //***********************************************************
  
  LEQ = END_DATA,
  GEQ,
  LT,
  GT,
  EQ,
  NEQ,
  
  //MATH
  ADD,
  SUB,
  MUL,
  DIV,
  REM,
  AND,
  OR,
  XOR,
  SHL,  //<<
  SHR,  //>>
  ELEM, //pop index, pop pointer, push pointer + index * OPERAND (element size)
  ADDV, //ADD THE OPERAND TO THE STACK TOP (x + 5, member offsets, constant indexes)
  SUBV, //SUBTRACT THE OPERAND FROM THE STACK TOP
  MULV, //MULTIPLY THE STACK TOP BY THE OPERAND
  DIVV, //DIVIDE THE STACK TOP BY THE OPERAND
  REMV, //REMAINDER OF THE STACK TOP DIVIDED BY THE OPERAND
  //UNARY: CHANGE THE STACK TOP IN PLACE
  NEG,  //-x
  LNOT, //!x
  BNOT, //~x
  //
  END_MATH, //*************************************************************
  
  //OUTPUT
  OUTV = END_MATH, //POP THE STACK TOP AND PRINT IT (AS A NUMBER, THEN A NEWLINE)
  OUTC, //POP THE STACK TOP AND PRINT IT AS A CHARACTER
  OUTS, //POP AN ADDRESS AND PRINT THE STRING THERE (UP TO A 0 BYTE)
  
  END_IO //***************************************************************
  
};

