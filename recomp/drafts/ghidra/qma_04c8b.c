/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_0abb at 141d:0abb
 * Census entries: 0C2D:0ABB
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_141d_0abb(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  char *pcVar4;
  uint uVar5;
  int iVar6;
  undefined2 *puVar7;
  int iVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  
  uVar12 = 0x4fe3;
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  if ((*(byte *)(iVar6 + 0x30) & 1) != 0) {
    return 0;
  }
  iVar1 = *(byte *)(iVar6 + 0x28) / 2 + 10;
  uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  iVar8 = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b) - (uint)*(byte *)(iVar6 + 0x2b);
  iVar2 = (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c) - (uint)*(byte *)(iVar6 + 0x2c);
  iVar2 = iVar8 * iVar8 + iVar2 * iVar2;
  uVar5 = 0;
  if (iVar1 * iVar1 <= iVar2) {
    return 0;
  }
  iVar1 = FUN_174e_0573(0x28,0x4fe3);
  if (((iVar1 < 2) && (iVar2 < 0x65)) && ((*(byte *)(iVar6 + 0x2d) & 2) != 0)) {
    uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
    uVar11 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar7 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b) * 400 +
                      (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c) * 8 + 4) * 4);
    uVar5 = FUN_141d_2648(*puVar7,puVar7[1],0x98);
    uVar5 = (uint)pcVar4 | uVar5;
    if ((uVar5 == 0) && ((*(byte *)((int)_DAT_5057_0143 + 0x30) & 0x10) == 0)) {
      FUN_3f51_41f9(iVar6,uVar9,1);
    }
  }
  if ((*(int *)(iVar6 + 0x10) != 0 || *(int *)(iVar6 + 0x12) != 0) &&
     ((*(byte *)((int)*(undefined4 *)(iVar6 + 0x10) + 0x2d) & 0x80) == 0)) {
    FUN_3f51_41f9(iVar6,uVar9,1);
  }
  if ((iVar2 < 10) && ((*(byte *)(iVar6 + 0x2d) & 2) != 0)) {
    uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
    uVar11 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar7 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)_DAT_5057_0143 + 0x2b) * 400 +
                      (uint)*(byte *)((int)_DAT_5057_0143 + 0x2c) * 8 + 4) * 4);
    uVar5 = FUN_141d_2648(*puVar7,puVar7[1],0x98);
    uVar5 = (uint)pcVar4 | uVar5;
    if (uVar5 == 0) {
      pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
      uVar10 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
      puVar7 = (undefined2 *)
               ((int)DAT_50ac_0012 +
               *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar6 + 0x2b) * 400 +
                        (uint)*(byte *)(iVar6 + 0x2c) * 8 + 4) * 4);
      uVar5 = FUN_141d_2648(*puVar7,puVar7[1],0x98);
      uVar5 = (uint)pcVar4 | uVar5;
      if (uVar5 == 0) {
        uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        uVar3 = FUN_141d_0ea1(*(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2c));
        uVar5 = uVar5 | uVar3;
        if ((uVar5 != 0) && ((*(byte *)((int)_DAT_5057_0143 + 0x30) & 0x10) == 0)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x198,(char *)s_broad_sword_50ae_43a2 + 5);
        }
        goto LAB_141d_0d4b;
      }
    }
    uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar6 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar6 + 0x2b),
                          *(undefined1 *)(iVar6 + 0x2c));
    if (uVar5 != 0 || iVar6 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x17f,(char *)s_broad_sword_50ae_43a2 + 5);
    }
  }
  else {
LAB_141d_0d4b:
    if ((*(byte *)(iVar6 + 0x2d) & 2) == 0) {
      if ((((*(char *)(iVar6 + 0x2f) != '\a') && (*(char *)(iVar6 + 0x2f) != '\b')) &&
          (*(char *)(iVar6 + 0x2f) != '\x04')) && (*(char *)(iVar6 + 0x2f) != '\x05')) {
        uVar10 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        if (((*(char *)(iVar6 + 0x2f) != '\0') || (*(byte *)((int)_DAT_5057_0143 + 0x2f) < 6)) &&
           ((*(char *)(iVar6 + 0x2f) != '\x06' || (2 < *(byte *)((int)_DAT_5057_0143 + 0x2f))))) {
          if ((*(char *)(iVar6 + 0x2f) != '\x02') && (*(char *)(iVar6 + 0x2f) != '\x05')) {
            return 0;
          }
          iVar1 = FUN_174e_0573(0x14,uVar12);
          if (iVar1 < 5) {
            return 0;
          }
        }
      }
      uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar1 = FUN_141d_0ea1(*(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c),
                            *(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                            *(undefined1 *)((int)_DAT_5057_0143 + 0x2c));
      if (uVar5 != 0 || iVar1 != 0) {
        *(uint *)(iVar6 + 0x12) = uVar5;
        *(int *)(iVar6 + 0x10) = iVar1;
        uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        uVar3 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                              *(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
        uVar5 = uVar5 | uVar3;
        if (uVar5 != 0) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1b9,
                        (char *)s_broad_sword_50ae_43a2 + 5);
          uVar9 = FUN_1f48_005f(iVar6,uVar9);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,uVar5);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1be,
                        (char *)s_broad_sword_50ae_43a2 + 5);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        return 1;
      }
    }
  }
  return 0;
}

