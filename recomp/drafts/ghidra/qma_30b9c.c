/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_168c at 3f51:168c
 * Census entries: 3761:168C
 */


undefined2 FUN_3f51_168c(undefined2 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  uint uVar2;
  int iVar3;
  char *pcVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined4 *puStack_6;
  int iStack_4;
  
  uVar7 = 0x4fe3;
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  iVar5 = (int)param_2;
  pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
  puVar1 = (undefined4 *)
           *(undefined4 *)
            ((int)DAT_50ac_000a +
            *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar5 + 0x2b) * 400 +
                    (uint)*(byte *)(iVar5 + 0x2c) * 8) * 4);
  while( true ) {
    puStack_6 = (undefined4 *)puVar1;
    iStack_4 = (int)((ulong)puVar1 >> 0x10);
    if (puStack_6 == (undefined4 *)0x0 && iStack_4 == 0) {
      *(byte *)(iVar5 + 0x30) = *(byte *)(iVar5 + 0x30) & 0xbf;
      return 1;
    }
    uVar2 = FUN_141d_2648(*(undefined2 *)(puStack_6 + 5),*(undefined2 *)((int)puStack_6 + 0x16),0x82
                          ,uVar7);
    uVar2 = (uint)pcVar4 | uVar2;
    if (uVar2 != 0) break;
    iVar3 = FUN_141d_2648(*(undefined2 *)(puStack_6 + 5),*(undefined2 *)((int)puStack_6 + 0x16),0x93
                          ,uVar7);
    if (uVar2 != 0 || iVar3 != 0) {
      FUN_3f51_1add(iVar5,uVar6,0,0);
      return 0;
    }
    puVar1 = (undefined4 *)*puVar1;
    pcVar4 = (char *)0x0;
  }
  FUN_3f51_1769(0x141d,iVar5,uVar6,0,0);
  return 0;
}

