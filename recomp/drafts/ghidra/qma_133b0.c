/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_0c00 at 227b:0c00
 * Census entries: 1A8B:0C00
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_227b_0c00(undefined4 param_1,byte param_2)

{
  byte bVar1;
  undefined2 uVar2;
  int iVar3;
  char *pcVar4;
  int iVar5;
  int *piVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  int local_12;
  int local_e;
  int iStack_c;
  undefined4 local_6;
  
  uVar2 = 0x227b;
  iVar9 = (int)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  if ((*(byte *)(iVar5 + 0x30) & 0x10) != 0) {
    uVar2 = FUN_227b_1441(iVar5,iVar9,param_2);
    return uVar2;
  }
  if (((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) ||
     (*(int *)(iVar5 + 0xc) != 0 || *(int *)(iVar5 + 0xe) != 0)) {
    iVar7 = FUN_227b_4018(iVar5,iVar9,0x4fe3);
    uVar2 = 0x3bd6;
    iVar8 = FUN_3bd6_2296(iVar5,iVar9,0x406,*(undefined1 *)((int)*(undefined4 *)(iVar5 + 0x14) + 6))
    ;
    if (iVar7 <= iVar8 * 10 + 0x32) goto LAB_227b_0d08;
    if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x1426,(char *)s_Opal_gem_50ae_4d61 + 3);
    }
    iVar7 = DAT_5057_0145;
    iVar8 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar5 + 0x2b),
                          *(undefined1 *)(iVar5 + 0x2c));
    if (iVar7 != 0 || iVar8 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x1443,(char *)s_Opal_gem_50ae_4d61 + 3);
    }
LAB_227b_1423:
    iVar7 = FUN_3bd6_2237(iVar5,iVar9);
    *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + iVar7;
  }
  else {
LAB_227b_0d08:
    if ((*(byte *)(iVar5 + 0x30) & 0x20) == 0) {
LAB_227b_0ecc:
      iVar8 = *(int *)((uint)param_2 * 2 + 0x10) + (uint)*(byte *)(iVar5 + 0x2c);
      iVar7 = *(int *)((uint)param_2 * 2 + 0x24) + (uint)*(byte *)(iVar5 + 0x2b);
      if (((*(byte *)(iVar5 + 0x30) & 0x40) != 0) &&
         (iVar3 = FUN_3f51_168c(uVar2,iVar5,iVar9), iVar3 == 0)) {
        return 1;
      }
      uVar2 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar6 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + iVar7 * 400 + iVar8 * 8 + 2) * 4);
      iStack_c = piVar6[1];
      local_e = *piVar6;
      if (iStack_c == 0 && local_e == 0) {
        uVar2 = 0x1af5;
        iVar3 = FUN_1af5_1b6a(iVar7,iVar8);
        if (iVar3 == 0) {
          pcVar4 = (char *)s_broad_sword_50ae_43a2 + 5;
          if (*(int *)((int)DAT_5057_0108 + iVar7 * 400 + iVar8 * 8 + 6) != 3) {
LAB_227b_1127:
            if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) {
              uVar11 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
              iVar3 = (int)DAT_5057_0108;
              if ((*(int *)(iVar3 + iVar7 * 400 + iVar8 * 8 + 6) == 3) ||
                 (*(int *)(iVar3 + iVar7 * 400 + iVar8 * 8 + 6) == 8)) {
                local_6 = *(undefined4 *)((int)*(undefined4 *)(iVar5 + 0x1c) + 4);
                iVar8 = (int)((ulong)local_6 >> 0x10);
                iVar7 = (int)local_6;
                if ((iVar7 != 0 || iVar8 != 0) &&
                   (((iVar3 = (uint)*(byte *)(iVar7 + 0x13) * 4,
                     (char *)*(int *)(iVar3 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8 ||
                     (*(int *)(iVar3 + 0x4187) + (uint)*(byte *)(iVar7 + 0x12) * 0xb != 0x3f6c)) ||
                    (*(char *)(iVar7 + 0xf) != '\x03')))) {
                  local_6 = 0;
                }
                if ((int)local_6 == 0 && local_6._2_2_ == 0) {
                  local_6 = *(undefined4 *)*(undefined4 *)(iVar5 + 0x1c);
                  iVar8 = (int)((ulong)local_6 >> 0x10);
                  iVar7 = (int)local_6;
                  if ((iVar7 != 0 || iVar8 != 0) &&
                     (((iVar3 = (uint)*(byte *)(iVar7 + 0x13) * 4,
                       (char *)*(int *)(iVar3 + 0x4189) != (char *)s_long_knife_50ae_43f6 + 8 ||
                       (*(int *)(iVar3 + 0x4187) + (uint)*(byte *)(iVar7 + 0x12) * 0xb != 0x3f6c))
                      || (*(char *)(iVar7 + 0xf) != '\x03')))) {
                    local_6 = 0;
                  }
                }
                if ((int)local_6 != 0 || local_6._2_2_ != 0) {
                  FUN_4625_1249(4);
                    /* WARNING: Subroutine does not return */
                  FUN_174e_030b(0x14ed,(char *)s_Opal_gem_50ae_4d61 + 3);
                }
                FUN_174e_04e7(uVar2,iVar5,iVar9,1,0);
              }
              else {
                uVar2 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
                piVar6 = (int *)((int)DAT_50ac_000a + *(int *)(iVar3 + iVar7 * 400 + iVar8 * 8) * 4)
                ;
                iVar7 = piVar6[1];
                iVar8 = *piVar6;
                if (iVar7 != 0 || iVar8 != 0) {
                  FUN_141d_3151(*(undefined2 *)(iVar8 + 0x14),*(undefined2 *)(iVar8 + 0x16),0x3ed,
                                iVar5,iVar9);
                }
              }
            }
            if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) {
              iVar7 = FUN_3bd6_2237(iVar5,iVar9);
              *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + iVar7;
            }
            return 0;
          }
          uVar2 = 0x141d;
          iVar3 = FUN_141d_2648(*(undefined2 *)(iVar5 + 8),*(undefined2 *)(iVar5 + 10),0x87);
          if (pcVar4 == (char *)0x0 && iVar3 == 0) goto LAB_227b_1127;
        }
        FUN_1af5_107b(iVar5,iVar9);
        FUN_1af5_0528(iVar7,iVar8,iVar5,iVar9);
        if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) {
          FUN_4625_1249(0);
          uVar2 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
          piVar6 = (int *)((int)DAT_50ac_000a +
                          *(int *)((int)DAT_5057_0108 + iVar7 * 400 + iVar8 * 8) * 4);
          iVar7 = piVar6[1];
          iVar8 = *piVar6;
          if (iVar7 != 0 || iVar8 != 0) {
            FUN_1d01_01b6(iVar8,iVar7,1,0);
          }
        }
        goto LAB_227b_1423;
      }
      if ((((DAT_5057_0145 != iVar9) || (DAT_5057_0143 != iVar5)) &&
          ((DAT_5057_0145 != iStack_c || (DAT_5057_0143 != local_e)))) &&
         ((*(int *)(iVar5 + 0xc) == 0 && *(int *)(iVar5 + 0xe) == 0 ||
          (*(int *)(local_e + 0xc) == 0 && *(int *)(local_e + 0xe) == 0)))) {
        iVar5 = DAT_5057_0145;
        iVar9 = FUN_174e_0573(10);
        if (6 < iVar9) {
          return 0;
        }
        bVar1 = *(byte *)(local_e + 0x2d);
        FUN_3f51_41f9(local_e,iStack_c,1);
        if (*(int *)(local_e + 0xc) == 0 && *(int *)(local_e + 0xe) == 0) {
          return 0;
        }
        if ((bVar1 & 4) == 0) {
          return 0;
        }
        uVar2 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar9 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                              *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                              *(undefined1 *)(local_e + 0x2b),*(undefined1 *)(local_e + 0x2c));
        if (iVar5 == 0 && iVar9 == 0) {
          return 0;
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x14cf,(char *)s_Opal_gem_50ae_4d61 + 3);
      }
      if (DAT_5057_0145 != iVar9) {
        return 0;
      }
      if (DAT_5057_0143 != iVar5) {
        return 0;
      }
    }
    else {
      uVar11 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      uVar10 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar6 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 +
                               ((uint)*(byte *)(iVar5 + 0x2b) + *(int *)((uint)param_2 * 2 + 0x24))
                               * 400 + ((uint)*(byte *)(iVar5 + 0x2c) +
                                       *(int *)((uint)param_2 * 2 + 0x10)) * 8 + 2) * 4);
      iStack_c = piVar6[1];
      local_e = *piVar6;
      if (((iStack_c == 0 && local_e == 0) || (DAT_5057_0145 != iVar9)) || (DAT_5057_0143 != iVar5))
      {
        for (local_12 = 1; local_12 < 10; local_12 = local_12 + 1) {
          if ((local_12 != 5) &&
             ((iVar7 = *(int *)((int)DAT_5057_0108 +
                                ((uint)*(byte *)(iVar5 + 0x2b) + *(int *)(local_12 * 2 + 0x24)) *
                                400 + ((uint)*(byte *)(iVar5 + 0x2c) + *(int *)(local_12 * 2 + 0x10)
                                      ) * 8 + 6), iVar7 == 3 || (iVar7 == 8)))) {
            if ((DAT_5057_0145 == iVar9) && (DAT_5057_0143 == iVar5)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x1460,(char *)s_Opal_gem_50ae_4d61 + 3);
            }
            uVar2 = 0x141d;
            iVar7 = DAT_5057_0145;
            iVar8 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                                  *(undefined1 *)(DAT_5057_0143 + 0x2c),
                                  *(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c));
            if (iVar7 != 0 || iVar8 != 0) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x147f,(char *)s_Opal_gem_50ae_4d61 + 3);
            }
            break;
          }
        }
        if (local_12 == 10) {
          if (DAT_5057_0145 != iVar9) {
            return 0;
          }
          if (DAT_5057_0143 != iVar5) {
            return 0;
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x149d,(char *)s_Opal_gem_50ae_4d61 + 3);
        }
        goto LAB_227b_0ecc;
      }
    }
    iVar7 = FUN_44f9_00dd(iVar5,iVar9,local_e,iStack_c);
    if (iVar7 != 0) {
      FUN_4625_1249(1);
      FUN_437f_0ea3(iVar5,iVar9,local_e,iStack_c);
    }
    iVar7 = FUN_44f9_04ea(iVar5,iVar9);
    iVar8 = FUN_3bd6_2237(iVar5,iVar9);
    *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + iVar8 / iVar7 + 1;
  }
  return 1;
}

