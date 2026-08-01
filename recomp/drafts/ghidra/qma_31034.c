/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1b24 at 3f51:1b24
 * Census entries: 3761:1B24
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3f51_1b24(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  undefined2 uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  
  uVar7 = (uint)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  iVar2 = FUN_3bd6_2296(iVar6,uVar7,0x406,*(undefined1 *)((int)*(undefined4 *)(iVar6 + 0x14) + 6),
                        0x4fe3);
  if (iVar2 - *(int *)((int)param_2 + 0x12) / 6 < 0x12) {
    uVar1 = *(undefined4 *)
             ((int)DAT_50ac_000a +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar6 + 0x2b) * 400 +
                     (uint)*(byte *)(iVar6 + 0x2c) * 8) * 4);
    if ((DAT_5057_0145 == uVar7) && (DAT_5057_0143 == iVar6)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x285,0x60d9);
    }
    uVar5 = DAT_5057_0145;
    uVar3 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar6 + 0x2b),
                          *(undefined1 *)(iVar6 + 0x2c));
    uVar5 = uVar5 | uVar3;
    if (uVar5 != 0) {
      uVar4 = FUN_1f48_005f(iVar6,uVar7);
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x29b,0x60d9,uVar4,
                    uVar5);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    *(byte *)(iVar6 + 0x30) = *(byte *)(iVar6 + 0x30) | 0x40;
    FUN_141d_26de(0,iVar6,uVar7,0,0,0,0,*(int *)((int)uVar1 + 8) * 0x32,0x96,0x40);
  }
  else {
    if ((DAT_5057_0145 == uVar7) && (DAT_5057_0143 == iVar6)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x252,0x60d9);
    }
    uVar5 = DAT_5057_0145;
    iVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar6 + 0x2b),
                          *(undefined1 *)(iVar6 + 0x2c));
    if (uVar5 != 0 || iVar2 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x26b,0x60d9);
    }
  }
  return 0;
}

