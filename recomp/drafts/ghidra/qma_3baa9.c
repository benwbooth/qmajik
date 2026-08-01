/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4ac8_0e29 at 4ac8:0e29
 * Census entries: 42D8:0E29
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4ac8_0e29(undefined4 param_1)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  uint in_DX;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  uVar7 = 0x4fe3;
  DAT_62bd_0040 = (uint)*(byte *)((int)DAT_5057_0135 + 0x2f);
  if ((*(byte *)((int)_DAT_5057_0143 + 0x2f) == DAT_62bd_0040) ||
     (iVar3 = FUN_174e_0573(0x14,0x4fe3), iVar3 < 0xd)) {
    uVar7 = 0;
  }
  else {
    uVar5 = (undefined2)((ulong)DAT_5057_0135 >> 0x10);
    uVar6 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    uVar4 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                          *(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                          *(undefined1 *)((int)DAT_5057_0135 + 0x2c));
    in_DX = in_DX | uVar4;
    if ((in_DX != 0) && (iVar3 = FUN_174e_0573(0x14,uVar7), iVar3 < 8)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2a6,0x62bd);
      uVar7 = FUN_1f48_005f((int)param_1,param_1._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,in_DX);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ab,0x62bd);
      uVar2 = *(undefined4 *)(DAT_62bd_0040 * 6 + 10);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,(int)uVar2,
                    (int)((ulong)uVar2 >> 0x10));
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    if ((((*(char *)((int)param_1 + 0x26) == '\x06') || (*(char *)((int)param_1 + 0x26) == '\f')) ||
        (*(char *)((int)param_1 + 0x26) == '\x0e')) ||
       (((*(char *)((int)param_1 + 0x26) == '\x0f' || (*(char *)((int)param_1 + 0x26) == '\x14')) ||
        ((*(char *)((int)param_1 + 0x26) == '\x16' || (*(char *)((int)param_1 + 0x26) == '\x17')))))
       ) {
      iVar3 = *(byte *)((int)param_1 + 0x28) / 10 + 1;
    }
    else {
      iVar3 = 1;
    }
    piVar1 = (int *)(DAT_62bd_0040 * 6 + 0xe);
    *piVar1 = *piVar1 + iVar3;
    if (*(int *)(DAT_62bd_0040 * 6 + 0xe) < 0x65) {
      uVar7 = *(undefined2 *)(DAT_62bd_0040 * 6 + 0xe);
    }
    else {
      uVar7 = 100;
    }
    *(undefined2 *)(DAT_62bd_0040 * 6 + 0xe) = uVar7;
    iVar3 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
    *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar3;
    uVar7 = 1;
  }
  return uVar7;
}

