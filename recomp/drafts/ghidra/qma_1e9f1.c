/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0b71 at 2de8:0b71
 * Census entries: 25F8:0B71
 */


/* WARNING: Type propagation algorithm not settling */

int __cdecl16far FUN_2de8_0b71(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined2 *puVar3;
  long lVar4;
  int iVar5;
  uint uVar6;
  undefined4 *puVar7;
  int iVar8;
  char *pcVar9;
  int iVar10;
  int *piVar11;
  uint uVar12;
  int iVar13;
  undefined2 uVar14;
  undefined2 uVar16;
  undefined2 unaff_SS;
  undefined2 uVar17;
  undefined4 local_18;
  int local_8;
  int local_6;
  int local_4;
  undefined2 uVar15;
  
  uVar17 = 0x4fe3;
  if ((int)param_1 == 0 && param_1._2_2_ == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x25df,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
  }
  iVar13 = 0;
  do {
    do {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x25e5,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
      }
      local_8 = 0;
      local_6 = 0;
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
        FUN_141d_153a(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),0,4,
                      *(undefined1 *)((int)param_1 + 0x2e),uVar17);
      }
      iVar5 = FUN_227b_17aa((int)param_1,param_1._2_2_,&local_8,unaff_SS,&local_6,unaff_SS);
      if (iVar5 == 0) {
        if (DAT_5057_0145 != param_1._2_2_) {
          return 0;
        }
        if (DAT_5057_0143 != (int)param_1) {
          return 0;
        }
        goto LAB_2de8_0c59;
      }
      if ((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) {
        iVar5 = local_8 - (uint)*(byte *)((int)param_1 + 0x2b);
        if (iVar5 < 0) {
          iVar5 = -iVar5;
        }
        if (1 < iVar5) {
LAB_2de8_0cb2:
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x25f9,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
        }
        iVar5 = local_6 - (uint)*(byte *)((int)param_1 + 0x2c);
        if (iVar5 < 0) {
          iVar5 = -iVar5;
        }
        if (1 < iVar5) goto LAB_2de8_0cb2;
      }
      iVar5 = local_8 - (uint)*(byte *)((int)param_1 + 0x2b);
      if (iVar5 < 0) {
        iVar5 = -iVar5;
      }
    } while (1 < iVar5);
    iVar5 = local_6 - (uint)*(byte *)((int)param_1 + 0x2c);
    if (iVar5 < 0) {
      iVar5 = -iVar5;
    }
  } while (1 < iVar5);
  uVar17 = (undefined2)((ulong)param_2 >> 0x10);
  iVar5 = (int)param_2;
  uVar12 = *(uint *)(iVar5 + 8) & 0x7fff;
  iVar10 = (int)DAT_5057_0108;
  uVar14 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  uVar15 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
  if (*(int *)(uVar12 * 0x21 + 0x11) != 0) {
    piVar11 = (int *)((int)DAT_50ac_000e + *(int *)(iVar10 + local_8 * 400 + local_6 * 8 + 2) * 4);
    iVar1 = piVar11[1];
    iVar2 = *piVar11;
    if (iVar1 != 0 || iVar2 != 0) {
      puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0x11) * 4 + 0x16d1);
      iVar13 = (*(code *)*puVar3)(0x227b,iVar2,iVar1,iVar5,uVar17);
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
        return 1;
      }
      if (iVar13 != 0) {
        iVar5 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
        *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar5;
        return iVar13;
      }
      return 0;
    }
  }
  if (*(int *)(uVar12 * 0x21 + 0xf) == 0) {
    if ((((*(byte *)((int)param_1 + 0x30) & 0x20) != 0) && (DAT_5057_0145 == param_1._2_2_)) &&
       (DAT_5057_0143 == (int)param_1)) {
LAB_2de8_11af:
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2645,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
    }
    if (*(int *)(uVar12 * 0x21 + 0x13) != 0) {
      puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0x13) * 4 + 0x16d1);
      (*(code *)*puVar3)(0x227b,iVar5,uVar17,local_8,local_6);
    }
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      return 1;
    }
  }
  else {
    uVar16 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      local_4 = 0;
      piVar11 = (int *)((int)DAT_50ac_000e + *(int *)(iVar10 + local_8 * 400 + local_6 * 8 + 2) * 4)
      ;
      iVar1 = piVar11[1];
      iVar2 = *piVar11;
      if ((iVar1 != DAT_5057_0145) || (iVar2 != DAT_5057_0143)) {
        local_4 = 0x66;
      }
      if ((local_4 != 0x66) && (local_4 != 0x65)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x2611,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
      }
      if (local_4 == 0x66) {
        if ((*(byte *)((int)param_1 + 0x30) & 0x20) != 0) goto LAB_2de8_11af;
        pcVar9 = (char *)s_long_knife_50ae_43f6 + 6;
        local_18 = (undefined4 *)
                   *(undefined4 *)
                    ((int)DAT_50ac_000a + *(int *)(iVar10 + local_8 * 400 + local_6 * 8) * 4);
        iVar10 = (int)((ulong)local_18 >> 0x10);
        if ((undefined4 *)local_18 != (undefined4 *)0x0 || iVar10 != 0) {
          iVar13 = FUN_2de8_0007((undefined4 *)local_18,iVar10);
          if (iVar13 != 1) {
            FUN_227b_0076();
            while( true ) {
              if ((undefined4 *)local_18 == (undefined4 *)0x0 && local_18._2_2_ == 0) break;
              if ((*(uint *)((undefined4 *)local_18 + 4) & 0x10) == 0) {
                uVar6 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_18 + 5),
                                      *(undefined2 *)((int)(undefined4 *)local_18 + 0x16),0x55);
                pcVar9 = (char *)((uint)pcVar9 | uVar6);
                if (pcVar9 == (char *)0x0) {
                  FUN_227b_00cb((undefined4 *)local_18,local_18._2_2_,0,0);
                }
              }
              while( true ) {
                if (((undefined4 *)local_18 == (undefined4 *)0x0 && local_18._2_2_ == 0) ||
                   ((*(uint *)((undefined4 *)local_18 + 4) & 1) == 0)) break;
                local_18 = (undefined4 *)*local_18;
              }
              if ((undefined4 *)local_18 != (undefined4 *)0x0 || local_18._2_2_ != 0) {
                local_18 = (undefined4 *)*local_18;
              }
            }
            lVar4 = ZEXT24(pcVar9) << 0x10;
            if ((DAT_5a14_0ec4 == 0) &&
               (lVar4 = (ulong)uVar12 * 0x21, *(int *)((int)lVar4 + 0x13) == 0)) goto LAB_2de8_105b;
            iVar13 = (int)((ulong)lVar4 >> 0x10);
            puVar7 = (undefined4 *)
                     FUN_227b_0453(0x25e5,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd,0);
            local_18 = (undefined4 *)CONCAT22(iVar13,puVar7);
            if (puVar7 == (undefined4 *)0x0 && iVar13 == 0) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x268a,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
            }
          }
          puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0xf) * 4 + 0x16d1);
          iVar13 = (*(code *)*puVar3)(0x227b,(undefined4 *)local_18,local_18._2_2_,iVar5,uVar17);
          return iVar13;
        }
        if (*(int *)(uVar12 * 0x21 + 0x13) != 0) {
          puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0x13) * 4 + 0x16d1);
          iVar13 = (*(code *)*puVar3)(0x227b,iVar5,uVar17,local_8,local_6);
        }
        if (iVar13 == 0) {
LAB_2de8_105b:
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x2673,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
        }
      }
      else {
        iVar10 = iVar1;
        FUN_227b_0076();
        FUN_227b_489a(iVar2,iVar1,0);
        iVar8 = FUN_227b_0453(0x25e5,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd,0);
        if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x268f,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
        }
        if (iVar8 != 0 || iVar10 != 0) {
          *(undefined1 *)(iVar8 + 0xd) = *(undefined1 *)(iVar2 + 0x2b);
          *(undefined1 *)(iVar8 + 0xe) = *(undefined1 *)(iVar2 + 0x2c);
          puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0xf) * 4 + 0x16d1);
          (*(code *)*puVar3)(0x227b,iVar8,iVar10,iVar5,uVar17);
          return 1;
        }
        if (*(int *)(uVar12 * 0x21 + 0x13) != 0) {
          puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0x13) * 4 + 0x16d1);
          iVar13 = (*(code *)*puVar3)(0x227b,iVar5,uVar17,local_8,local_6);
        }
        if (iVar13 == 0) {
LAB_2de8_0c59:
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x25f1,(char *)s_sprig_of_poison_ivy_50ae_4fe8 + 0xd);
        }
      }
      return 0;
    }
    piVar11 = (int *)((int)DAT_50ac_000a + *(int *)(iVar10 + local_8 * 400 + local_6 * 8) * 4);
    iVar10 = piVar11[1];
    iVar1 = *piVar11;
    if (iVar10 == 0 && iVar1 == 0) {
      if (*(int *)(uVar12 * 0x21 + 0x13) != 0) {
        puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0x13) * 4 + 0x16d1);
        iVar13 = (*(code *)*puVar3)(0x227b,iVar5,uVar17,local_8,local_6);
      }
    }
    else {
      puVar3 = (undefined2 *)(*(int *)(uVar12 * 0x21 + 0xf) * 4 + 0x16d1);
      iVar13 = (*(code *)*puVar3)(0x227b,iVar1,iVar10,iVar5,uVar17);
    }
    if (iVar13 == 0) {
      return 0;
    }
  }
  iVar13 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar13;
  return 1;
}

