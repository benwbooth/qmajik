/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1608 at 3bd6:1608
 * Census entries: 33E6:1608
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_1608(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  char *pcVar2;
  undefined2 uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  char *pcVar8;
  int iVar9;
  int iVar10;
  undefined2 uVar11;
  undefined2 unaff_SS;
  uint local_14;
  uint local_12;
  char *local_10;
  int local_e;
  undefined2 uStack_c;
  undefined2 local_a;
  int local_8;
  int local_6;
  int local_4;
  
  iVar10 = (int)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  if ((*(byte *)(iVar6 + 0x2d) & 0x80) == 0) {
    uVar11 = (undefined2)((ulong)param_2 >> 0x10);
    iVar7 = (int)param_2;
    if (*(int *)(iVar7 + 0xc) != 0x80) {
      iVar9 = *(int *)(iVar7 + 0x12);
      local_4 = FUN_3bd6_14fc(iVar6,iVar10,0x1d,0x4fe3);
      if ((DAT_5057_0145 != iVar10) || (DAT_5057_0143 != iVar6)) {
        local_4 = local_4 * 3;
      }
      if (0x5a < local_4) {
        local_4 = 0x5a;
      }
      iVar9 = iVar9 - (iVar9 * local_4) / 100;
      if (iVar9 < 0) {
        iVar9 = 0;
      }
      piVar1 = (int *)((int)*(undefined4 *)(iVar6 + 0x14) + 0x10);
      *piVar1 = *piVar1 - iVar9;
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1b4,0x60a4);
      if ((DAT_5057_0145 == iVar10) && (DAT_5057_0143 == iVar6)) {
        FUN_4625_1249(0xe);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x1c7,0x60a4);
      }
      iVar5 = DAT_5057_0145;
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8d,0x60a4);
      uVar3 = FUN_1f48_005f(iVar6,iVar10);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar3,iVar5);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1d7,0x60a4);
      iVar4 = FUN_174e_0573(0x32);
      if ((iVar4 < 0x1a) && (0xc < iVar9)) {
        iVar7 = FUN_174e_0573(5);
        iVar7 = (iVar7 + -1) * 4;
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                      *(undefined2 *)(iVar7 + 6),*(undefined2 *)(iVar7 + 8));
        uVar11 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar6 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                              *(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
        if (iVar5 != 0 || iVar6 != 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x1db,0x60a4);
      }
      if (-1 < *(int *)((int)*(undefined4 *)(iVar6 + 0x14) + 0x10)) {
        local_10 = (char *)(*(int *)(iVar7 + 0x12) / 7);
        pcVar2 = (char *)CONCAT22(*(int *)(iVar7 + 0x12) % 7,local_10);
        if (*(byte *)(iVar6 + 0x2a) < 0x14) {
          pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
          pcVar8 = (char *)pcVar2 + 0x14;
        }
        else if (*(byte *)(iVar6 + 0x2a) < 0x32) {
          pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
          pcVar8 = (char *)pcVar2;
        }
        else if (*(byte *)(iVar6 + 0x2a) < 100) {
          pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
          pcVar8 = (char *)s_you_must_have_two_potions__5f81_0601 + 0xb + (int)(char *)pcVar2;
        }
        else if (*(byte *)(iVar6 + 0x2a) < 0xaf) {
          pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
          pcVar8 = (char *)s_it_was_not_blind__5f81_05ef + 9 + (int)(char *)pcVar2;
        }
        else if (*(byte *)(iVar6 + 0x2a) < 0xfa) {
          pcVar2 = (char *)(ZEXT24(local_10) * 0x14);
          pcVar8 = (char *)s_you_were_not_blind__5f81_05db + 9 + (int)(char *)pcVar2;
        }
        else {
          pcVar8 = (char *)0x0;
        }
        uVar11 = (undefined2)((ulong)pcVar2 >> 0x10);
        if (0 < (int)pcVar8) {
          local_e = FUN_141d_2521(iVar6,iVar10,0xb,0,pcVar8,0,0);
          *(uint *)(local_e + 0xc) = *(uint *)(local_e + 0xc) | 1;
          uStack_c = uVar11;
          do {
            local_6 = FUN_174e_0573(9);
          } while (local_6 == 5);
          iVar7 = (int)pcVar8 % 10;
          FUN_3bd6_1b84(*(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c),&local_14,
                        unaff_SS,&local_12,unaff_SS,(int)pcVar8 / 10,local_6);
          local_a = FUN_31b3_00f9(0x3f,0,local_14 << 8 | local_12,0,0);
          local_8 = iVar7;
          FUN_31b3_01cb(local_e,uStack_c,local_a,iVar7);
          local_14 = (uint)*(byte *)(iVar6 + 0x2b);
          local_12 = (uint)*(byte *)(iVar6 + 0x2c);
          FUN_3f51_3481(iVar6,iVar10,local_e,uStack_c);
          if ((DAT_5057_0145 == iVar10) && (DAT_5057_0143 == iVar6)) {
            if ((*(byte *)(iVar6 + 0x2d) & 4) != 0) {
              FUN_3f51_41f9(iVar6,iVar10,1);
            }
            if ((*(byte *)(iVar6 + 0x2b) != local_14) && (*(byte *)(iVar6 + 0x2c) != local_12)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x201,0x60a4);
            }
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x221,0x60a4);
          }
        }
        return 0;
      }
      FUN_1f48_1a4b(iVar6,iVar10);
    }
  }
  return 1;
}

