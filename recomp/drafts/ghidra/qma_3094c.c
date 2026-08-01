/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_143c at 3f51:143c
 * Census entries: 3761:143C
 */


undefined2
FUN_3f51_143c(undefined2 param_1,undefined4 param_2,undefined2 param_3,undefined2 param_4)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 local_6;
  undefined2 uStack_4;
  
  FUN_4625_1249(0xe,0x4fe3);
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar4 = (int)param_2;
  uVar1 = *(uint *)(iVar4 + 8);
  uVar2 = (uint)*(byte *)((uVar1 & 0x7fff) * 0x21 + 3);
  iVar3 = *(int *)(iVar4 + 0x12) / (int)uVar2;
  uStack_4 = *(int *)(iVar4 + 0x12) % (int)uVar2;
  if (uVar1 == 0x804f) {
    local_6 = FUN_31b3_00f9(0x803e,0,*(undefined2 *)(iVar4 + 0x12),0,0);
  }
  else if (uVar1 == 0x8051) {
    local_6 = FUN_31b3_00f9(0x803d,0,*(undefined2 *)(iVar4 + 0x12),0,0);
  }
  else {
    local_6 = FUN_31b3_00f9(0x803f,0,*(undefined2 *)(iVar4 + 0x12),0,0);
  }
  FUN_2de8_2e6e(local_6,uStack_4,iVar3,param_3,param_4);
  *(int *)(local_6 + 0x12) = *(int *)(iVar4 + 0x12) / 2 + 1;
  *(undefined2 *)(local_6 + 8) = 0x802a;
  FUN_2de8_2e6e(local_6,uStack_4,iVar3 / 2 + 1,param_3,param_4);
  *(undefined2 *)(local_6 + 8) = 0x801f;
  FUN_2de8_2e6e(local_6,uStack_4,iVar3 / 2 + 1,param_3,param_4);
  if (uVar1 == 0x804f) {
    *(undefined2 *)(local_6 + 8) = 0x8020;
    FUN_2de8_2e6e(local_6,uStack_4,iVar3 / 7 + 1,param_3,param_4);
  }
  else if (uVar1 == 0x8051) {
    *(undefined2 *)(local_6 + 8) = 0x8014;
    FUN_2de8_2e6e(local_6,uStack_4,iVar3 / 2 + 1,param_3,param_4);
  }
  FUN_437f_0767(local_6,uStack_4);
  FUN_2de8_2d71(DAT_5057_0143,DAT_5057_0145);
  return 1;
}

