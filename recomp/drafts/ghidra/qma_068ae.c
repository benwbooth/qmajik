/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_26de at 141d:26de
 * Census entries: 0C2D:26DE
 */


undefined2 __cdecl16far
FUN_141d_26de(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4,
             undefined2 param_5,undefined2 param_6,undefined2 param_7,int param_8,undefined2 param_9
             ,undefined2 param_10)

{
  int iVar1;
  undefined2 in_DX;
  
  iVar1 = FUN_141d_27a9(0x4fe3);
  *(int *)(iVar1 + 8) = DAT_5057_011e + param_8;
  *(undefined2 *)(iVar1 + 10) = param_1;
  *(undefined2 *)(iVar1 + 0xc) = param_9;
  *(undefined2 *)(iVar1 + 0x10) = param_7;
  *(undefined2 *)(iVar1 + 0xe) = param_6;
  *(undefined2 *)(iVar1 + 0x14) = param_5;
  *(undefined2 *)(iVar1 + 0x12) = param_4;
  *(undefined2 *)(iVar1 + 0x18) = param_3;
  *(undefined2 *)(iVar1 + 0x16) = param_2;
  *(undefined2 *)(iVar1 + 0x1a) = param_10;
  FUN_141d_2753(iVar1,in_DX);
  return 0;
}

