/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0059 at 2de8:0059
 * Census entries: 25F8:0059
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_2de8_0059(undefined4 param_1)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  undefined2 uVar4;
  
  if (((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) &&
     (uVar3 = DAT_5057_0145,
     iVar1 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                           *(undefined1 *)((int)param_1 + 0x2c),0x4fe3), iVar1 != 0)) {
    uVar2 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x43d
                         );
    uVar3 = uVar3 | uVar2;
    if ((uVar3 == 0) ||
       (uVar4 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10),
       iVar1 = FUN_141d_2648(*(undefined2 *)((int)_DAT_5057_0143 + 8),
                             *(undefined2 *)((int)_DAT_5057_0143 + 10),0x39),
       uVar3 != 0 || iVar1 != 0)) {
      uVar4 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar1 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                            *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                            *(undefined1 *)((int)param_1 + 0x2b),
                            *(undefined1 *)((int)param_1 + 0x2c));
      if (iVar1 == 0) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x25d7,
                      (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
      }
      else {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x25da,
                      (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
        iVar1 = (uint)*(byte *)((int)param_1 + 0x27) * 0xc;
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      *(undefined2 *)(iVar1 + 0x313e),*(undefined2 *)(iVar1 + 0x3140));
      }
    }
    else {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x25cd,
                    (char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
    }
    iVar1 = FUN_174e_0573(0xd);
    iVar1 = iVar1 + -1;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar1 * 4 + 0x1999),*(undefined2 *)(iVar1 * 4 + 0x199b));
    if (((iVar1 == 0) || (iVar1 == 2)) || ((iVar1 == 5 || (iVar1 == 0xb)))) {
      FUN_2de8_01fc((int)param_1,param_1._2_2_);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 0;
}

