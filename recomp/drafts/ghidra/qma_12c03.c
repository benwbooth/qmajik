/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_0453 at 227b:0453
 * Census entries: 1A8B:0453
 */


/* WARNING: Removing unreachable block (ram,0x00022fce) */
/* WARNING: Removing unreachable block (ram,0x00022ffe) */
/* WARNING: Removing unreachable block (ram,0x00022fdc) */
/* WARNING: Removing unreachable block (ram,0x00022feb) */
/* WARNING: Removing unreachable block (ram,0x00022ffd) */
/* WARNING: Removing unreachable block (ram,0x00023004) */
/* WARNING: Removing unreachable block (ram,0x0002300a) */
/* WARNING: Removing unreachable block (ram,0x00023012) */

undefined2 __cdecl16far FUN_227b_0453(undefined2 param_1,undefined2 param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  int local_12;
  
  uVar8 = 0x4fe3;
  if (DAT_5a14_0ec4 == 0) {
    return 0;
  }
  if (param_3 == 0) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,param_1,param_2,0x4fe3)
    ;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13dd,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,DAT_5a14_0df2,
                  DAT_5a14_0df4);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13e0,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
    iVar1 = (DAT_5a14_0ec4 + -1) * 4;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar1 + 0xdf2),*(undefined2 *)(iVar1 + 0xdf4));
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13e4,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  if (DAT_5a14_0ec4 < 0xf) {
    iVar1 = DAT_5a14_0ec4 + -1;
  }
  else {
    iVar1 = 0xe;
  }
  if (DAT_5a14_0ec4 < 0x10) {
    iVar2 = DAT_5a14_0ec4 + 1;
  }
  else {
    iVar2 = 0x10;
  }
  FUN_227b_0206(iVar2);
  FUN_227b_018a(iVar2);
  local_12 = 1;
  for (iVar2 = 0; iVar2 < iVar1 + 1; iVar2 = iVar2 + 1) {
    uVar7 = 0x6194;
    FUN_1000_11c6(DAT_6194_098b,(DAT_6194_09a9 / 2 + 5) * local_12 + DAT_6194_09a3);
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13ed,
                  (char *)s_Opal_gem_50ae_4d61 + 3,iVar2 * 0x40 + 0xb2,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
    iVar3 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    if (*(int *)(iVar2 * 0x40 + 0xee) == 0 && *(int *)(iVar2 * 0x40 + 0xf0) == 0) break;
    uVar4 = FUN_1d01_05e5(*(undefined2 *)(iVar2 * 0x40 + 0xee),*(undefined2 *)(iVar2 * 0x40 + 0xf0))
    ;
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13ed,
                  (char *)s_Opal_gem_50ae_4d61 + 3,uVar4,uVar7);
    iVar5 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    if (0x38 < iVar3 + iVar5) {
      iVar6 = FUN_2bbc_150a(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      *(undefined1 *)
       ((iVar6 - (int)((char *)s_you_were_not_blind__5f81_05db + 0xd + iVar3 + iVar5)) + 6) = 0;
    }
    FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    local_12 = local_12 + 1;
  }
  FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,param_1,param_2,uVar8);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13de,
                (char *)s_Opal_gem_50ae_4d61 + 3);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,DAT_5a14_0df2,
                DAT_5a14_0df4);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13e0,
                (char *)s_Opal_gem_50ae_4d61 + 3);
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                *(undefined2 *)(iVar1 * 4 + 0xdf2),*(undefined2 *)(iVar1 * 4 + 0xdf4));
  if (0xf < DAT_5a14_0ec4) {
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x13f0,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
  }
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x140e,
                (char *)s_Opal_gem_50ae_4d61 + 3);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

