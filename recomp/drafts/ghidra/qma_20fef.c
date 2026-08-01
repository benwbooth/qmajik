/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_316f at 2de8:316f
 * Census entries: 25F8:316F
 */


undefined2 __cdecl16far FUN_2de8_316f(undefined4 param_1,int param_2,int param_3)

{
  byte *pbVar1;
  undefined2 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  undefined2 uVar10;
  bool bVar11;
  int local_16;
  undefined2 local_6;
  int local_4;
  
  uVar10 = (undefined2)((ulong)param_1 >> 0x10);
  iVar7 = (int)param_1;
  local_16 = *(int *)(iVar7 + 0x12) /
             (int)(uint)*(byte *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 3) + 1;
  uVar2 = *(undefined2 *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 0x15);
  if ((4 < local_16) && (5 < (*(uint *)(iVar7 + 8) & 0x7fff))) {
    local_16 = 5;
  }
  if ((*(uint *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 9) & 0x80) == 0) {
    local_6 = 0xffff;
  }
  else {
    local_6 = 1;
  }
  iVar3 = FUN_2de8_2d17(param_2 - local_16,0x4fe3);
  iVar4 = FUN_2de8_2d17(param_2 + local_16);
  iVar5 = FUN_2de8_2d44(param_3 - local_16);
  iVar6 = FUN_2de8_2d44(param_3 + local_16);
  bVar11 = (*(uint *)((*(uint *)(iVar7 + 8) & 0x7fff) * 0x21 + 9) & 0x10) != 0;
  for (iVar8 = iVar3; local_4 = iVar5, iVar8 <= iVar4; iVar8 = iVar8 + 1) {
    FUN_3f51_044f(0x2de8,param_2,param_3,iVar8,iVar5,bVar11);
    FUN_3f51_044f(0x2de8,param_2,param_3,iVar8,iVar6,bVar11);
  }
  for (; local_4 <= iVar6; local_4 = local_4 + 1) {
    FUN_3f51_044f(0x2de8,param_2,param_3,iVar3,local_4,bVar11);
    FUN_3f51_044f(0x2de8,param_2,param_3,iVar4,local_4,bVar11);
  }
  for (iVar8 = 0; iVar8 <= local_16; iVar8 = iVar8 + 1) {
    for (iVar9 = param_2 - iVar8; iVar9 <= param_2 + iVar8; iVar9 = iVar9 + 1) {
      if ((iVar3 <= iVar9) && (iVar9 <= iVar4)) {
        if ((iVar5 <= param_3 - iVar8) &&
           ((*(byte *)((int)DAT_5057_013b + iVar9 * 100 + (param_3 - iVar8) * 2 + 1) & 2) != 0)) {
          FUN_2de8_34f9(iVar9,param_3 - iVar8,uVar2,*(undefined2 *)(iVar7 + 0x12),local_6);
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar9 * 100 + (param_3 - iVar8) * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if ((param_3 + iVar8 <= iVar6) &&
           ((*(byte *)((int)DAT_5057_013b + iVar9 * 100 + (param_3 + iVar8) * 2 + 1) & 2) != 0)) {
          FUN_2de8_34f9(iVar9,param_3 + iVar8,uVar2,*(undefined2 *)(iVar7 + 0x12),local_6);
          pbVar1 = (byte *)((int)DAT_5057_013b + iVar9 * 100 + (param_3 + iVar8) * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
      }
    }
    for (local_4 = param_3 - iVar8; local_4 <= param_3 + iVar8; local_4 = local_4 + 1) {
      if ((iVar5 <= local_4) && (local_4 <= iVar6)) {
        if ((iVar3 <= param_2 - iVar8) &&
           ((*(byte *)((int)DAT_5057_013b + (param_2 - iVar8) * 100 + local_4 * 2 + 1) & 2) != 0)) {
          FUN_2de8_34f9(param_2 - iVar8,local_4,uVar2,*(undefined2 *)(iVar7 + 0x12),local_6);
          pbVar1 = (byte *)((int)DAT_5057_013b + (param_2 - iVar8) * 100 + local_4 * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
        if ((param_2 + iVar8 <= iVar4) &&
           ((*(byte *)((int)DAT_5057_013b + (param_2 + iVar8) * 100 + local_4 * 2 + 1) & 2) != 0)) {
          FUN_2de8_34f9(param_2 + iVar8,local_4,uVar2,*(undefined2 *)(iVar7 + 0x12),local_6);
          pbVar1 = (byte *)((int)DAT_5057_013b + (param_2 + iVar8) * 100 + local_4 * 2 + 1);
          *pbVar1 = *pbVar1 & 0xfd;
        }
      }
    }
  }
  return 0;
}

