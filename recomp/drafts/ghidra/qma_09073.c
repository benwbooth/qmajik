/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_1b93 at 174e:1b93
 * Census entries: 0F5E:1B93
 */


undefined2 __cdecl16far FUN_174e_1b93(int param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  int *piVar3;
  int unaff_SI;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int local_e;
  int local_c;
  int local_8;
  int local_6;
  undefined2 local_4;
  
  uVar7 = 0x4fe3;
  if (param_2 == 0) {
    local_6 = DAT_5057_0120 * 0x32 + 100;
  }
  else {
    local_6 = param_2;
  }
  local_8 = 0;
  local_c = 0;
  iVar4 = 0x32;
  local_e = 0x19;
  if (param_1 == 1) {
    iVar2 = FUN_4eff_001e(0x4fe3);
    unaff_SI = (iVar2 % 4) * 2 + 2;
  }
  else if (param_1 == 2) {
    do {
      iVar2 = FUN_4eff_001e(uVar7);
      unaff_SI = (iVar2 % 4) * 2 + 1;
    } while (unaff_SI == 5);
  }
  else if (param_1 == 3) {
    do {
      iVar2 = FUN_4eff_001e(uVar7);
      unaff_SI = iVar2 % 9 + 1;
    } while (unaff_SI == 5);
  }
  bVar1 = false;
  while (!bVar1) {
    iVar2 = FUN_1af5_1663(*(int *)(unaff_SI * 2 + 0x24) + iVar4,
                          *(int *)(unaff_SI * 2 + 0x10) + local_e,unaff_SI,2);
    if (iVar2 == 1) {
      if (param_1 == 1) {
        iVar2 = FUN_4eff_001e(uVar7);
        unaff_SI = (iVar2 % 4) * 2 + 2;
      }
      else if (param_1 == 2) {
        do {
          iVar2 = FUN_4eff_001e(uVar7);
          unaff_SI = (iVar2 % 4) * 2 + 1;
        } while (unaff_SI == 5);
      }
      else if (param_1 == 3) {
        do {
          iVar2 = FUN_4eff_001e(uVar7);
          unaff_SI = iVar2 % 9 + 1;
        } while (unaff_SI == 5);
      }
      local_c = local_c + 1;
      if (0x10 < local_c) {
        local_c = 0;
        do {
          do {
            iVar4 = FUN_4eff_001e();
            iVar4 = iVar4 % 0x60 + 2;
            iVar2 = FUN_4eff_001e();
            local_e = iVar2 % 0x2e + 2;
            uVar5 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
            iVar2 = (int)DAT_5057_0108;
          } while (*(int *)(iVar2 + iVar4 * 400 + local_e * 8 + 6) != 2);
          uVar6 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
          piVar3 = (int *)((int)DAT_50ac_000a + *(int *)(iVar2 + iVar4 * 400 + local_e * 8) * 4);
        } while (*piVar3 != 0 || piVar3[1] != 0);
        if ((param_2 == 0) && (*(int *)(iVar2 + iVar4 * 400 + local_e * 8 + 6) != 6)) {
          FUN_1d01_000d(iVar4,local_e,DAT_5057_0120);
        }
      }
    }
    else {
      iVar4 = *(int *)(unaff_SI * 2 + 0x24) + iVar4;
      local_e = *(int *)(unaff_SI * 2 + 0x10) + local_e;
      FUN_1af5_0a30(iVar4,local_e,DAT_5057_0120);
      if (DAT_5057_0120 < 10) {
        local_4 = 100;
      }
      else if (DAT_5057_0120 < 0x14) {
        local_4 = 200;
      }
      else {
        local_4 = 6000;
      }
      iVar2 = FUN_174e_0573(local_4);
      if ((iVar2 < 2) && (*(int *)((int)DAT_5057_0108 + iVar4 * 400 + local_e * 8 + 6) != 6)) {
        FUN_1d01_000d(iVar4,local_e,DAT_5057_0120);
      }
      iVar2 = FUN_4eff_001e();
      if (iVar2 % 10 < 3) {
        if (param_1 == 1) {
          iVar2 = FUN_4eff_001e();
          unaff_SI = (iVar2 % 4) * 2 + 2;
        }
        else if (param_1 == 2) {
          do {
            iVar2 = FUN_4eff_001e();
            unaff_SI = (iVar2 % 4) * 2 + 1;
          } while (unaff_SI == 5);
        }
        else if (param_1 == 3) {
          do {
            iVar2 = FUN_4eff_001e();
            unaff_SI = iVar2 % 9 + 1;
          } while (unaff_SI == 5);
        }
      }
    }
    local_8 = local_8 + 1;
    if (local_8 == local_6) {
      bVar1 = true;
    }
  }
  return 0;
}

