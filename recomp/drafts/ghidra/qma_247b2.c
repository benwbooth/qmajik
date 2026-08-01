/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2c82 at 31b3:2c82
 * Census entries: 29C3:2C82
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_2c82(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  int iVar6;
  
  iVar6 = (int)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  if ((*(byte *)(iVar5 + 0x2d) & 0x80) == 0) {
    iVar2 = FUN_3bd6_14fc(iVar5,iVar6,0x32,0x4fe3);
    if (iVar2 == 0) {
LAB_31b3_2d1b:
      iVar3 = FUN_141d_1753(1,*(int *)((int)param_2 + 0x12) / 5 + 1,3);
      piVar1 = (int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10);
      *piVar1 = *piVar1 - (iVar3 * (100 - iVar2)) / 100;
      if (((DAT_5057_0145 == iVar6) && (DAT_5057_0143 == iVar5)) &&
         (iVar2 = FUN_174e_0573(0x14), iVar2 < 7)) {
        FUN_4625_1249(0x13);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x5fa,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      if (*(int *)((int)*(undefined4 *)(iVar5 + 0x14) + 0x10) < 0) {
        if ((DAT_5057_0145 == iVar6) && (DAT_5057_0143 == iVar5)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x612,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        iVar2 = DAT_5057_0145;
        iVar3 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                              *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar5 + 0x2b),
                              *(undefined1 *)(iVar5 + 0x2c));
        if (iVar2 != 0 || iVar3 != 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x628,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        FUN_1f48_1a4b(iVar5,iVar6);
        goto LAB_31b3_2e1e;
      }
    }
    else {
      if ((DAT_5057_0145 != iVar6) || (DAT_5057_0143 != iVar5)) {
        iVar2 = iVar2 * 3;
      }
      if (100 < iVar2) {
        iVar2 = 100;
      }
      iVar3 = FUN_174e_0573(100);
      if (iVar2 <= iVar3) goto LAB_31b3_2d1b;
      if ((DAT_5057_0145 == iVar6) && (DAT_5057_0143 == iVar5)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x59d,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
    }
    uVar4 = 0;
  }
  else {
LAB_31b3_2e1e:
    uVar4 = 1;
  }
  return uVar4;
}

