/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_000b at 4625:000b
 * Census entries: 3E35:000B
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4625_000b(void)

{
  int iVar1;
  int iVar2;
  undefined2 in_DX;
  int extraout_DX;
  char *pcVar3;
  uint uVar4;
  undefined2 uVar5;
  int local_1e;
  undefined2 local_16 [2];
  undefined2 local_12;
  undefined2 local_10;
  int local_e;
  int local_c;
  int local_a;
  int local_6;
  
  uVar5 = 0x4fe3;
  local_a = FUN_4ec3_000a(0x4fe3);
  for (pcVar3 = (char *)0x0; pcVar3 < (char *)s_can_t_disarm_traps_while_flying__5ba1_0758 + 0x18;
      pcVar3 = pcVar3 + 1) {
  }
  for (pcVar3 = (char *)0x0; pcVar3 < (char *)s_can_t_disarm_traps_while_flying__5ba1_0758 + 0x18;
      pcVar3 = pcVar3 + 1) {
  }
  for (pcVar3 = (char *)0x0; pcVar3 < (char *)s_can_t_disarm_traps_while_flying__5ba1_0758 + 0x18;
      pcVar3 = pcVar3 + 1) {
  }
  for (pcVar3 = (char *)0x0; pcVar3 < (char *)s_can_t_disarm_traps_while_flying__5ba1_0758 + 0x18;
      pcVar3 = pcVar3 + 1) {
  }
  for (pcVar3 = (char *)0x0; pcVar3 < (char *)s_can_t_disarm_traps_while_flying__5ba1_0758 + 0x18;
      pcVar3 = pcVar3 + 1) {
  }
  local_6 = FUN_4ec3_000a(uVar5);
  uVar4 = local_6 - local_a;
  if (uVar4 < 0x14) {
    if (uVar4 < 0x10) {
      if (uVar4 < 0xc) {
        if (uVar4 < 7) {
          if (uVar4 < 3) {
            DAT_6194_001c = 1;
          }
          else {
            DAT_6194_001c = 2;
          }
        }
        else {
          DAT_6194_001c = 3;
        }
      }
      else {
        DAT_6194_001c = 5;
      }
    }
    else {
      DAT_6194_001c = 0x11;
    }
  }
  else {
    DAT_6194_001c = 0x14;
  }
  local_16[0] = 0;
  FUN_1000_0b29(local_16);
  iVar1 = FUN_1000_04cd();
  if (iVar1 != 0) {
    uVar5 = FUN_1000_0357(iVar1);
    FUN_4dcc_0007(0x9b2,0x6194,uVar5,in_DX);
    FUN_4dcc_0007(0x9c6,0x6194);
    FUN_4c30_0016(1);
  }
  uVar5 = FUN_1000_123f();
  local_10 = 0x6194;
  local_12 = 0x9f4;
  iVar1 = FUN_2bbc_152b(uVar5,in_DX,0x9f4,0x6194);
  if (iVar1 == 0) {
    DAT_6194_000e = 1;
    FUN_4dcc_0007(0x9f8,0x6194);
    iVar1 = FUN_141d_3114();
    if (iVar1 == 0x79) {
      DAT_6194_000c = 0x23;
      FUN_1000_0f28(0);
      DAT_6194_0128 = 0x11;
      DAT_6194_012c = 0x72;
      DAT_6194_012a = 10;
      DAT_6194_012e = 0x2c;
      DAT_6194_0971 = 2;
      DAT_6194_09ab = 0x4e;
      DAT_6194_098d = 0x23;
      DAT_6194_09a3 = 9;
      DAT_6194_098b = 9;
      FUN_4625_1faa();
      FUN_4f4a_0043(0x134,0x6194,0xa11,0x6194,0xa14,0x6194);
      DAT_6194_001e = 3;
      DAT_6194_0020 = 2;
    }
    else {
      DAT_6194_0128 = 0x12;
      DAT_6194_012c = 0x30;
      DAT_6194_012a = 10;
      DAT_6194_012e = 0x2c;
      DAT_6194_09ab = 0x35;
      DAT_6194_098d = 0x1e;
      DAT_6194_09a3 = 9;
      DAT_6194_098b = 0x15;
      DAT_6194_0971 = 0;
      FUN_4f4a_0043(0x134,0x6194,0xa11,0x6194,0xa18,0x6194);
      DAT_6194_001e = 1;
      DAT_6194_0020 = 1;
    }
    DAT_6194_0022 = 1;
    FUN_4625_2186();
    DAT_6194_099b = 0;
    DAT_6194_09a1 = 0;
    DAT_6194_0999 = 0;
    DAT_6194_09ad = 0;
    DAT_6194_099d = 3;
    DAT_6194_09a7 = 0;
    DAT_6194_0997 = 0;
  }
  local_10 = 0x6194;
  local_12 = 0xa1d;
  iVar1 = FUN_2bbc_152b(uVar5,in_DX,0xa1d,0x6194);
  if (iVar1 == 0) {
    DAT_6194_0971 = 1;
    DAT_6194_0128 = 0x11;
    DAT_6194_012c = 0x30;
    DAT_6194_012a = 6;
    iVar1 = FUN_1000_0fae();
    if ((((iVar1 == 1) || (iVar1 == 0)) || (iVar1 == 1)) || (iVar1 == 1)) {
      DAT_6194_012e = 0xf;
    }
    else {
      DAT_6194_012e = 10;
    }
    if (iVar1 == 0) {
      DAT_6194_099b = 0;
      DAT_6194_09a1 = 0;
      DAT_6194_0999 = 0;
      DAT_6194_09ad = 0;
      DAT_6194_099d = 1;
      DAT_6194_09a7 = 0;
      DAT_6194_0997 = 0;
    }
    else {
      if (iVar1 == 1) {
        DAT_6194_099b = 0;
        DAT_6194_09a1 = 0;
        DAT_6194_0999 = 0;
        DAT_6194_09ad = 0;
        DAT_6194_099d = 0xf;
        DAT_6194_09a7 = 0;
        DAT_6194_0997 = 0;
        DAT_6194_09a3 = 0x10;
        DAT_6194_098b = 0x14;
        FUN_4f4a_0043(0x134,0x6194,0xa11,0x6194,0xa24,0x6194);
      }
      else {
        DAT_6194_099b = 0;
        DAT_6194_09a1 = 0;
        DAT_6194_0999 = 0;
        DAT_6194_09ad = 0;
        DAT_6194_099d = 0xf;
        DAT_6194_09a7 = 0;
        DAT_6194_0997 = 0;
        DAT_6194_09a3 = 0x17;
        DAT_6194_098b = 0x14;
        FUN_4f4a_0043(0x134,0x6194,0xa11,0x6194,0xa28,0x6194);
      }
      FUN_4625_2186();
    }
    DAT_6194_09ab = 0x35;
    DAT_6194_098d = 0x1f;
  }
  FUN_1000_17ab(0,2);
  FUN_1000_19b0(1,1,1,1);
  FUN_1000_17ec(0,0,0);
  FUN_1000_19b0(DAT_6194_0128,DAT_6194_012c,DAT_6194_012a,DAT_6194_012e);
  DAT_6194_09a9 = DAT_6194_09a3;
  if (DAT_6194_0971 == 2) {
    DAT_6194_0993 = DAT_6194_098b;
  }
  else {
    DAT_6194_0993 = DAT_6194_098b / 2;
  }
  FUN_1000_1b97(0x1000,0);
  iVar1 = extraout_DX;
  FUN_1000_109d();
  FUN_1000_1f02(DAT_6194_099d);
  local_e = FUN_1000_168b(0,0,DAT_6194_098b,DAT_6194_09a3);
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa11,0x6194,0x134,0x6194
               );
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa2c,0x6194);
  iVar2 = FUN_4cbd_0050(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8004,0x180);
  if (iVar2 == -1) {
    FUN_1000_17ec(0,0,0);
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa31,0x6194);
    FUN_1000_20d0(1,1,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa50,0x6194);
    FUN_1000_20d0(1,2,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    FUN_4eae_0003();
    FUN_4c30_0016(1);
  }
  for (local_1e = 0; local_1e < 6; local_1e = local_1e + 1) {
    iVar1 = local_e >> 0xf;
    DAT_6194_0130 = FUN_4c39_022d(local_e,iVar1);
    DAT_6194_0132 = iVar1;
    FUN_4d54_0008(iVar2,DAT_6194_0130,iVar1,local_e);
    iVar1 = DAT_6194_0132;
    uVar5 = DAT_6194_0130;
    *(int *)(local_1e * 4 + 0x975) = DAT_6194_0132;
    *(undefined2 *)(local_1e * 4 + 0x973) = uVar5;
  }
  FUN_4d45_0003(iVar2);
  DAT_5057_0110 = FUN_4c39_0009(local_e);
  iVar2 = DAT_6194_09a9 % 2;
  DAT_5057_0112 = iVar1;
  local_e = FUN_1000_168b(0,0,DAT_6194_0993,DAT_6194_09a9 / 2 + 5);
  DAT_5057_0100 = FUN_4c39_0009(local_e);
  _DAT_5057_0102 = iVar2;
  FUN_1000_220c(1,1,DAT_6194_098b,DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112);
  FUN_1000_220c(1,1,DAT_6194_0993,DAT_6194_09a9 / 2 + 5,DAT_5057_0100,_DAT_5057_0102);
  iVar1 = FUN_1000_217d(0x9f6,0x6194);
  DAT_6194_0995 = iVar1 + 1;
  if (DAT_6194_0971 == 0) {
    DAT_6194_098d = 0x1e;
  }
  else if (DAT_6194_0971 == 2) {
    DAT_6194_098d = 0x23;
  }
  else {
    DAT_6194_098d = 0x1f;
  }
  local_c = FUN_1000_168b(0,0,DAT_6194_098b * DAT_6194_098d,(DAT_6194_09a9 / 2 + 5) * 5 + -1);
  iVar1 = local_c >> 0xf;
  DAT_5057_0104 = FUN_4c39_022d(local_c,iVar1);
  _DAT_5057_0106 = iVar1;
  return 0;
}

