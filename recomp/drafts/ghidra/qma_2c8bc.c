/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0b5c at 3bd6:0b5c
 * Census entries: 33E6:0B5C
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_0b5c(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  
  uVar9 = 0x4fe3;
  uVar7 = (uint)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  if ((*(byte *)(iVar6 + 0x2d) & 0x80) == 0) {
    uVar8 = (undefined2)((ulong)param_2 >> 0x10);
    if (*(int *)((int)param_2 + 0xc) != 0x80) {
      iVar2 = FUN_174e_0573(4,0x4fe3);
      if (iVar2 != 1) {
        iVar2 = *(int *)((int)param_2 + 0x12);
        if ((DAT_5057_0145 == uVar7) && (DAT_5057_0143 == iVar6)) {
          FUN_4625_1249(0x13);
          iVar6 = FUN_174e_0573(10,uVar9);
          if (5 < iVar6) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0xe0,0x60a4);
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0xcd,0x60a4);
        }
        uVar5 = DAT_5057_0145;
        iVar3 = FUN_174e_0573(10,uVar9);
        if (iVar3 < 6) {
          uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
          uVar4 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                                *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                                *(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
          uVar5 = uVar5 | uVar4;
          if (uVar5 != 0) {
            FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8d,0x60a4);
            uVar9 = FUN_1f48_005f(iVar6,uVar7);
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,uVar5);
            FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x120,0x60a4);
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
          }
        }
        iVar3 = FUN_3bd6_14fc(iVar6,uVar7,0x44);
        if ((DAT_5057_0145 != uVar7) || (DAT_5057_0143 != iVar6)) {
          iVar3 = iVar3 * 3;
        }
        if (0x5a < iVar3) {
          iVar3 = 0x5a;
        }
        iVar2 = iVar2 - (iVar2 * iVar3) / 100;
        if (iVar2 < 0) {
          iVar2 = 0;
        }
        else {
          iVar2 = iVar2 / 2;
        }
        piVar1 = (int *)((int)*(undefined4 *)(iVar6 + 0x14) + 0x10);
        *piVar1 = *piVar1 - iVar2;
        if (*(int *)((int)*(undefined4 *)(iVar6 + 0x14) + 0x10) < 0) {
          FUN_1f48_1a4b(iVar6,uVar7);
          return 1;
        }
      }
      return 0;
    }
  }
  return 1;
}

