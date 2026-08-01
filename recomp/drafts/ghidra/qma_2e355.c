/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_25f5 at 3bd6:25f5
 * Census entries: 33E6:25F5
 */


undefined2 __cdecl16far FUN_3bd6_25f5(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  int *piVar1;
  int iVar2;
  int in_DX;
  int iVar3;
  int iVar4;
  
  FUN_4625_1249(2,0x4fe3);
  FUN_141d_3223(param_2,param_3,0x405);
  iVar4 = (int)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0xb);
  if (in_DX != 0 || iVar2 != 0) {
    piVar1 = (int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10);
    *piVar1 = *piVar1 - (int)((uint)*(byte *)(iVar3 + 0x2a) * *(int *)(iVar2 + 0x12)) / 1000;
  }
  if (*(int *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x10) < 0) {
    FUN_1f48_1a4b(iVar3,iVar4);
  }
  if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) {
    FUN_4874_0143(iVar3,iVar4);
  }
  return 0;
}

