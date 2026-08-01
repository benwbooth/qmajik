/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_20cb at 174e:20cb
 * Census entries: 0F5E:20CB
 */


undefined2 __cdecl16far FUN_174e_20cb(void)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  for (iVar2 = 0; iVar2 < 100; iVar2 = iVar2 + 1) {
    for (iVar3 = 0; iVar3 < 0x32; iVar3 = iVar3 + 1) {
      FUN_1af5_0afe(iVar2,iVar3,3,0);
      uVar4 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar1 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar3 * 8) * 4);
      if (*piVar1 != 0 || piVar1[1] != 0) {
        FUN_1af5_1432(iVar2,iVar3);
      }
      uVar4 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
      piVar1 = (int *)((int)DAT_50ac_0012 +
                      *(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar3 * 8 + 4) * 4);
      if (*piVar1 != 0 || piVar1[1] != 0) {
        FUN_1af5_1592(iVar2,iVar3);
      }
      uVar4 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar1 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar3 * 8 + 2) * 4);
      if (*piVar1 != 0 || piVar1[1] != 0) {
        FUN_1af5_14ff(iVar2,iVar3);
      }
    }
  }
  FUN_437f_0b6f(uVar5);
  return 0;
}

