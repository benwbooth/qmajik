/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_01c8 at 2bbc:01c8
 * Census entries: 23CC:01C8
 */


/* WARNING: Removing unreachable block (ram,0x0002bff0) */
/* WARNING: Removing unreachable block (ram,0x0002c033) */
/* WARNING: Removing unreachable block (ram,0x0002c001) */
/* WARNING: Removing unreachable block (ram,0x0002c017) */
/* WARNING: Removing unreachable block (ram,0x0002c030) */
/* WARNING: Removing unreachable block (ram,0x0002c041) */

undefined2 __cdecl16far FUN_2bbc_01c8(undefined2 param_1,undefined2 param_2)

{
  undefined2 uVar1;
  undefined2 in_DX;
  int iVar2;
  int local_c;
  int local_a;
  
  if (DAT_5a14_0ec4 != 0) {
    if (DAT_5a14_0ec4 < 0xf) {
      iVar2 = DAT_5a14_0ec4 + -1;
    }
    else {
      iVar2 = 0xe;
    }
    FUN_1000_109d(0x4fe3);
    FUN_4625_0f4d();
    local_a = 1;
    for (local_c = 0; local_c < iVar2 + 1; local_c = local_c + 1) {
      if (*(int *)(local_c * 0x40 + 0xee) != 0 || *(int *)(local_c * 0x40 + 0xf0) != 0) {
        uVar1 = FUN_1d01_05e5(*(undefined2 *)(local_c * 0x40 + 0xee),
                              *(undefined2 *)(local_c * 0x40 + 0xf0));
        FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4c,
                      (char *)s_yellow_fungus_50ae_4fa2 + 7,local_c * 0x40 + 0xb2,
                      (char *)s_Opal_gem_50ae_4d61 + 3,uVar1,in_DX);
        in_DX = 0x6194;
        FUN_4625_0e55(DAT_6194_099d,DAT_6194_098b,(DAT_6194_09a9 / 2 + 5) * local_a + DAT_6194_09a3,
                      6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        local_a = local_a + 1;
      }
    }
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,param_1,param_2);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x51,
                  (char *)s_yellow_fungus_50ae_4fa2 + 7);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,DAT_5a14_0df2,
                  DAT_5a14_0df4);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x54,
                  (char *)s_yellow_fungus_50ae_4fa2 + 7);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar2 * 4 + 0xdf2),*(undefined2 *)(iVar2 * 4 + 0xdf4));
    if (0xe < DAT_5a14_0ec4) {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x58,
                    (char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x7e,
                  (char *)s_yellow_fungus_50ae_4fa2 + 7);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 0;
}

