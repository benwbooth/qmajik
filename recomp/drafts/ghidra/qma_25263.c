/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_3733 at 31b3:3733
 * Census entries: 29C3:3733
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_3733(undefined4 param_1)

{
  byte *pbVar1;
  undefined1 uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  int local_8;
  int local_6;
  
  iVar7 = (int)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  uVar3 = (uint)*(byte *)(iVar6 + 0x2b);
  uVar4 = (uint)*(byte *)(iVar6 + 0x2c);
  FUN_4625_1249(0xd,0x4fe3);
  FUN_1af5_107b(iVar6,iVar7);
  if ((DAT_5057_0145 == iVar7) && (DAT_5057_0143 == iVar6)) {
    FUN_1000_11c6(((uVar3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((uVar4 - DAT_5057_0116) + 1) * DAT_6194_09a3);
    uVar2 = FUN_1d01_0eef(uVar3,uVar4);
    iVar6 = FUN_141d_1a33(uVar3,uVar4);
    if (iVar6 != 0) {
      FUN_1000_16bc(((uVar3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((uVar4 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
      DAT_5057_0060 = uVar2;
      FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x71e,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  pbVar1 = (byte *)((int)DAT_5057_013b + uVar3 * 100 + uVar4 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  local_6 = -1;
  local_8 = -1;
  while ((((iVar5 = FUN_4eb8_0006(local_8 - uVar3), 10 < iVar5 ||
           (iVar5 = FUN_4eb8_0006(local_6 - uVar4), 10 < iVar5)) ||
          (iVar5 = FUN_174e_2374(local_8,local_6), iVar5 == 0)) ||
         (iVar5 = FUN_1af5_1b6a(local_8,local_6), iVar5 == 0))) {
    local_8 = FUN_174e_0573(100);
    local_6 = FUN_174e_0573(0x32);
  }
  *(byte *)(iVar6 + 0x30) = *(byte *)(iVar6 + 0x30) & 0xfb;
  FUN_1af5_1f73(local_8,local_6,iVar6,iVar7);
  if ((DAT_5057_0145 == iVar7) && (DAT_5057_0143 == iVar6)) {
    iVar5 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
    if (iVar5 == 0) {
      uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar5 = (int)_DAT_5057_0143;
      FUN_141d_153a(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),0,4,
                    CONCAT11(0x50,*(undefined1 *)(iVar5 + 0x2e)));
    }
    FUN_2de8_2d71(iVar6,iVar7);
  }
  return 1;
}

