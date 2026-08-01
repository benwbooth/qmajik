/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_2e6e at 2de8:2e6e
 * Census entries: 25F8:2E6E
 */


undefined2 __cdecl16far FUN_2de8_2e6e(undefined4 param_1,int param_2,int param_3,int param_4)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  undefined2 uVar9;
  bool bVar10;
  int local_4;
  
  iVar2 = FUN_2de8_2d17(param_3 - param_2,0x4fe3);
  iVar3 = FUN_2de8_2d17(param_3 + param_2);
  iVar4 = FUN_2de8_2d44(param_4 - param_2);
  iVar5 = FUN_2de8_2d44(param_4 + param_2);
  iVar6 = (int)param_1;
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  if ((4 < param_2) && (5 < (*(uint *)(iVar6 + 8) & 0x7fff))) {
    param_2 = 5;
  }
  bVar10 = (*(uint *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 9) & 0x10) != 0;
  for (iVar7 = iVar2; local_4 = iVar4, iVar7 <= iVar3; iVar7 = iVar7 + 1) {
    FUN_3f51_044f(0x2de8,param_3,param_4,iVar7,iVar4,bVar10);
    FUN_3f51_044f(0x2de8,param_3,param_4,iVar7,iVar5,bVar10);
  }
  for (; local_4 <= iVar5; local_4 = local_4 + 1) {
    FUN_3f51_044f(0x2de8,param_3,param_4,iVar2,local_4,bVar10);
    FUN_3f51_044f(0x2de8,param_3,param_4,iVar3,local_4,bVar10);
  }
  for (iVar7 = 0; iVar7 <= param_2; iVar7 = iVar7 + 1) {
    for (iVar8 = param_3 - iVar7; iVar8 <= param_3 + iVar7; iVar8 = iVar8 + 1) {
      if ((iVar2 <= iVar8) && (iVar8 <= iVar3)) {
        if ((iVar4 <= param_4 - iVar7) &&
           ((*(byte *)((int)DAT_5057_013b + iVar8 * 100 + (param_4 - iVar7) * 2 + 1) & 2) != 0)) {
          FUN_2de8_21f1(iVar8,param_4 - iVar7,iVar6,uVar9);
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar8 * 100 + (param_4 - iVar7) * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if ((param_4 + iVar7 <= iVar5) &&
           ((*(byte *)((int)DAT_5057_013b + iVar8 * 100 + (param_4 + iVar7) * 2 + 1) & 2) != 0)) {
          FUN_2de8_21f1(iVar8,param_4 + iVar7,iVar6,uVar9);
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar8 * 100 + (param_4 + iVar7) * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
      }
    }
    for (local_4 = param_4 - iVar7; local_4 <= param_4 + iVar7; local_4 = local_4 + 1) {
      if ((iVar4 <= local_4) && (local_4 <= iVar5)) {
        if ((iVar2 <= param_3 - iVar7) &&
           ((*(byte *)((int)DAT_5057_013b + (param_3 - iVar7) * 100 + local_4 * 2 + 1) & 2) != 0)) {
          FUN_2de8_21f1(param_3 - iVar7,local_4,iVar6,uVar9);
          pbVar1 = (byte *)((int)DAT_5057_013b + (param_3 - iVar7) * 100 + local_4 * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if ((param_3 + iVar7 <= iVar3) &&
           ((*(byte *)((int)DAT_5057_013b + (param_3 + iVar7) * 100 + local_4 * 2 + 1) & 2) != 0)) {
          FUN_2de8_21f1(param_3 + iVar7,local_4,iVar6,uVar9);
          pbVar1 = (byte *)((int)DAT_5057_013b + (param_3 + iVar7) * 100 + local_4 * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
      }
    }
  }
  return 0;
}

