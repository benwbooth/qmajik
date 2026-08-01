/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2453 at 3bd6:2453
 * Census entries: 33E6:2453
 */


undefined2 __cdecl16far
FUN_3bd6_2453(undefined4 param_1,undefined4 param_2,int param_3,uint param_4)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int local_8;
  uint local_6;
  
  uVar7 = 0x4fe3;
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  iVar1 = FUN_3bd6_2296(iVar4,uVar5,0x406,*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x14) + 6),
                        0x4fe3);
  local_8 = (iVar1 / 6) * 100;
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  iVar1 = (int)param_2;
  local_6 = (uint)*(byte *)(iVar1 + 0xc);
  if (local_6 == 0) {
    local_6 = 10;
  }
  if (10 < local_6) {
    local_8 = local_8 / (int)local_6;
  }
  if (local_8 < 1) {
    FUN_1af5_1e4d(*(undefined1 *)(iVar1 + 0xd),*(undefined1 *)(iVar1 + 0xe),iVar1,uVar6);
  }
  else {
    iVar4 = FUN_3bd6_2296(iVar4,uVar5,0x41e,*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x14) + 7),
                          uVar7);
    uVar2 = FUN_174e_0573(100);
    if (iVar4 * 3 + 4 < (int)uVar2) {
      iVar4 = FUN_174e_0573(3);
      param_3 = (param_3 + 2) - iVar4;
      if (param_3 < 1) {
        param_3 = 1;
      }
      if (0x62 < param_3) {
        param_3 = 0x62;
      }
      iVar4 = FUN_174e_0573(3);
      uVar2 = (param_4 + 2) - iVar4;
      param_4 = uVar2;
      if ((int)uVar2 < 1) {
        param_4 = 1;
      }
      if (0x30 < (int)param_4) {
        param_4 = 0x30;
      }
    }
    iVar4 = FUN_1d01_117a(iVar1,uVar6,0xb,0,local_8,0,0);
    *(uint *)(iVar4 + 0xc) = *(uint *)(iVar4 + 0xc) | 1;
    uVar3 = uVar2;
    uVar5 = FUN_31b3_00f9(0x3f,0,param_3 << 8 | param_4,0,0);
    FUN_31b3_01cb(iVar4,uVar2,uVar5,uVar3);
    FUN_3f51_2f37(iVar1,uVar6,iVar4,uVar2);
  }
  return 0;
}

