/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_01b6 at 1d01:01b6
 * Census entries: 1511:01B6
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_1d01_01b6(int *param_1)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int *piVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined4 local_e;
  
  uVar8 = 0x4fe3;
  if ((int *)param_1 != (int *)0x0 || param_1._2_2_ != 0) {
    uVar1 = *(undefined4 *)
             ((int)DAT_50ac_000e +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)(int *)param_1 + 0xd) * 400 +
                      (uint)*(byte *)((int *)param_1 + 7) * 8 + 2) * 4);
    if ((DAT_5057_0145 == (uint)((ulong)uVar1 >> 0x10)) && (DAT_5057_0143 == (int)uVar1)) {
      local_e = param_1;
      iVar6 = 0;
      uVar4 = DAT_5057_0145;
      while( true ) {
        if ((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) break;
        iVar2 = FUN_141d_2648(((int *)local_e)[10],((int *)local_e)[0xb],0x55);
        if (uVar4 == 0 && iVar2 == 0) {
          iVar6 = iVar6 + 1;
          param_1 = local_e;
          uVar1 = *(undefined4 *)((uint)*(byte *)((int)(int *)local_e + 0x13) * 4 + 0x4187);
          uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)((int *)local_e + 9) * 0xb + 5);
          uVar4 = 0;
          if ((*(uint *)((int)uVar1 + (uint)*(byte *)((int)(int *)local_e + 0xf) * 0x21 + 0x1f) &
              0x8000) != 0) {
            uVar3 = FUN_141d_2648(((int *)local_e)[10],((int *)local_e)[0xb],0x54);
            uVar4 = uVar4 | uVar3;
            if (uVar4 != 0) {
              while( true ) {
                if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
                   ((*local_e != 0 || ((int *)local_e)[1] != 0 &&
                    ((*(uint *)((int)*(undefined4 *)local_e + 0x10) & 0x10) == 0)))) break;
                while( true ) {
                  if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
                     ((((int *)local_e)[8] & 1U) == 0)) break;
                  local_e = *(int **)local_e;
                }
                if ((int *)local_e != (int *)0x0 || local_e._2_2_ != 0) {
                  local_e = *(int **)local_e;
                }
              }
            }
          }
        }
        else {
          uVar1 = *(undefined4 *)((uint)*(byte *)((int)(int *)local_e + 0x13) * 4 + 0x4187);
          uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)((int *)local_e + 9) * 0xb + 5);
          uVar4 = 0;
          if ((*(uint *)((int)uVar1 + (uint)*(byte *)((int)(int *)local_e + 0xf) * 0x21 + 0x1f) &
              0x8000) != 0) {
            while( true ) {
              if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
                 ((*local_e != 0 || ((int *)local_e)[1] != 0 &&
                  ((*(uint *)((int)*(undefined4 *)local_e + 0x10) & 0x10) == 0)))) break;
              while( true ) {
                if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
                   ((((int *)local_e)[8] & 1U) == 0)) break;
                local_e = *(int **)local_e;
              }
              if ((int *)local_e != (int *)0x0 || local_e._2_2_ != 0) {
                local_e = *(int **)local_e;
              }
            }
          }
        }
        while( true ) {
          if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
             ((((int *)local_e)[8] & 1U) == 0)) break;
          local_e = *(int **)local_e;
        }
        if ((int *)local_e != (int *)0x0 || local_e._2_2_ != 0) {
          local_e = *(int **)local_e;
        }
      }
      if (iVar6 != 0) {
        uVar7 = (undefined2)((ulong)param_1 >> 0x10);
        piVar5 = (int *)param_1;
        iVar2 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)piVar5 + 0xd),
                              (char)piVar5[7],uVar8);
        if (iVar2 == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b((char *)s_axe_of_chopping_50ae_4464 + 0xd,(char *)s_long_knife_50ae_43f6 + 8
                       );
        }
        if (1 < iVar6) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b((char *)s_polearm_50ae_448b + 1,(char *)s_long_knife_50ae_43f6 + 8);
        }
        uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
        iVar6 = (int)_DAT_5057_0143;
        if (((*(byte *)(iVar6 + 0x30) & 0x20) == 0) && ((*(byte *)(iVar6 + 0x30) & 0x10) == 0)) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        (char *)s_Thor_s_hammer_50ae_44ac + 9,(char *)s_long_knife_50ae_43f6 + 8);
          uVar8 = FUN_1d01_05e5(piVar5,uVar7);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,uVar4);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
        iVar6 = FUN_141d_1128(iVar6,uVar8,*(undefined1 *)((int)piVar5 + 0xd),(char)piVar5[7]);
        if (iVar6 != 0) {
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        (char *)s_spiked_hammer_50ae_449e + 6,(char *)s_long_knife_50ae_43f6 + 8);
          uVar8 = FUN_1d01_05e5(piVar5,uVar7);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar8,uVar4);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
      }
    }
  }
  return 0;
}

