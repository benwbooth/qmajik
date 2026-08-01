/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_1cde at 4625:1cde
 * Census entries: 3E35:1CDE
 */


undefined2 __cdecl16far
FUN_4625_1cde(undefined2 param_1,undefined2 param_2,undefined2 param_3,int param_4)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  for (iVar1 = 0; iVar1 < param_4; iVar1 = iVar1 + 1) {
    FUN_4f46_0005(param_1,uVar2);
    FUN_4ec8_0002(param_3);
    FUN_4f46_0005(param_2);
    FUN_4ec8_0002(param_3);
  }
  FUN_4f46_0038();
  return 0;
}

