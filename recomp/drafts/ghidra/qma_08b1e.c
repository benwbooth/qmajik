/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_163e at 174e:163e
 * Census entries: 0F5E:163E
 */


undefined2 __cdecl16far FUN_174e_163e(undefined2 param_1,undefined2 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 local_6;
  
  uVar5 = 0x4fe3;
  local_6 = 0;
  iVar1 = FUN_174e_0573(5,0x4fe3);
  do {
    iVar2 = FUN_174e_0573(9,uVar5);
  } while (iVar2 == 5);
  for (iVar4 = 0; iVar4 < 4; iVar4 = iVar4 + 1) {
    iVar3 = FUN_174e_16ea(param_1,param_2,iVar2,iVar1 + 5);
    if (iVar3 != 0) {
      local_6 = 1;
    }
    iVar2 = *(int *)(*(int *)(iVar2 * 4 + 0x38) * 4 + 0x38);
  }
  FUN_1d01_172c(DAT_5057_0120 + 2,DAT_5057_0120 / 0x14 + 1,param_1,param_2);
  return local_6;
}

