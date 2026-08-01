/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_3803 at 2721:3803
 * Census entries: 1F31:3803
 */


undefined2 __cdecl16far FUN_2721_3803(undefined4 param_1)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  int *piVar3;
  undefined2 *puVar4;
  uint uVar5;
  undefined2 *puVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  undefined4 *puVar10;
  int iVar11;
  undefined2 uVar12;
  int iVar13;
  undefined2 uVar14;
  undefined2 uVar15;
  undefined4 local_12;
  undefined4 local_e;
  undefined4 local_a;
  
  uVar15 = 0x4fe3;
  uVar12 = (undefined2)((ulong)param_1 >> 0x10);
  iVar9 = (int)param_1;
  uVar5 = (uint)*(byte *)(iVar9 + 0x2b) - (uint)*(byte *)((int)*(undefined4 *)(iVar9 + 0x10) + 0x2b)
  ;
  uVar7 = (int)uVar5 >> 0xf;
  if ((10 < (int)((uVar5 ^ uVar7) - uVar7)) ||
     (uVar5 = (uint)*(byte *)(iVar9 + 0x2c) -
              (uint)*(byte *)((int)*(undefined4 *)(iVar9 + 0x10) + 0x2c), uVar7 = (int)uVar5 >> 0xf,
     10 < (int)((uVar5 ^ uVar7) - uVar7))) {
    return 0;
  }
  if (*(int *)(iVar9 + 0x1c) == 0 && *(int *)(iVar9 + 0x1e) == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x9b3,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
  }
  puVar1 = *(undefined4 **)*(undefined4 *)(iVar9 + 0x1c);
  iVar13 = (int)((ulong)puVar1 >> 0x10);
  puVar10 = (undefined4 *)puVar1;
  if (puVar10 == (undefined4 *)0x0 && iVar13 == 0) {
    return 0;
  }
  uVar2 = *(undefined4 *)((uint)*(byte *)((int)puVar10 + 0x13) * 4 + 0x4187);
  uVar14 = (undefined2)((ulong)uVar2 >> 0x10);
  iVar13 = (int)uVar2 + (uint)*(byte *)((int)puVar10 + 0x12) * 0xb;
  if (((char *)*(int *)(iVar13 + 7) != (char *)s_long_knife_50ae_43f6 + 8) ||
     (*(int *)(iVar13 + 5) != 0x1c30)) {
    puVar1 = (undefined4 *)*(undefined4 *)((int)*(undefined4 *)(iVar9 + 0x1c) + 4);
    iVar13 = (int)((ulong)puVar1 >> 0x10);
    puVar10 = (undefined4 *)puVar1;
    if (puVar10 == (undefined4 *)0x0 && iVar13 == 0) {
      return 0;
    }
    uVar2 = *(undefined4 *)((uint)*(byte *)((int)puVar10 + 0x13) * 4 + 0x4187);
    uVar14 = (undefined2)((ulong)uVar2 >> 0x10);
    iVar13 = (int)uVar2 + (uint)*(byte *)((int)puVar10 + 0x12) * 0xb;
    if (((char *)*(int *)(iVar13 + 7) != (char *)s_long_knife_50ae_43f6 + 8) ||
       (*(int *)(iVar13 + 5) != 0x1c30)) {
      puVar1 = (undefined4 *)*(undefined4 *)(iVar9 + 0x18);
      while( true ) {
        local_e._0_2_ = (undefined4 *)puVar1;
        local_e._2_2_ = (int)((ulong)puVar1 >> 0x10);
        if (((undefined4 *)local_e == (undefined4 *)0x0 && local_e._2_2_ == 0) ||
           ((uVar2 = *(undefined4 *)
                      ((uint)*(byte *)((int)(undefined4 *)local_e + 0x13) * 4 + 0x4187),
            uVar14 = (undefined2)((ulong)uVar2 >> 0x10),
            iVar13 = (int)uVar2 + (uint)*(byte *)((int)(undefined4 *)local_e + 0x12) * 0xb,
            (char *)*(int *)(iVar13 + 7) == (char *)s_long_knife_50ae_43f6 + 8 &&
            (*(int *)(iVar13 + 5) == 0x1c30)))) break;
        puVar1 = (undefined4 *)*puVar1;
      }
    }
  }
  local_e = puVar1;
  if ((undefined4 *)local_e == (undefined4 *)0x0 && local_e._2_2_ == 0) {
    return 0;
  }
  piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
  if ((((int *)piVar3)[1] == local_e._2_2_) && ((undefined4 *)*piVar3 == (undefined4 *)local_e)) {
    puVar4 = (undefined2 *)*(undefined4 *)(iVar9 + 0x1c);
    iVar13 = FUN_141d_3223(*puVar4,((undefined2 *)puVar4)[1],0x3eb,0x4fe3);
    if (iVar13 == 0) goto LAB_2721_39e6;
LAB_2721_3a36:
    iVar13 = FUN_3bd6_2237(iVar9,uVar12);
    *(int *)(iVar9 + 0x24) = *(int *)(iVar9 + 0x24) + iVar13;
  }
  else {
LAB_2721_39e6:
    uVar14 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
    iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c);
    iVar13 = *(int *)(iVar11 + 6);
    if ((iVar13 == local_e._2_2_) && ((undefined4 *)*(int *)(iVar11 + 4) == (undefined4 *)local_e))
    {
      piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
      iVar13 = ((int *)piVar3)[1];
      if (((iVar13 != local_e._2_2_) || ((undefined4 *)*piVar3 != (undefined4 *)local_e)) &&
         (uVar14 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10),
         iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c),
         iVar11 = FUN_141d_3223(*(undefined2 *)(iVar11 + 4),*(undefined2 *)(iVar11 + 6),0x3eb,uVar15
                               ), iVar11 != 0)) goto LAB_2721_3a36;
    }
    iVar11 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_e + 5),
                           *(undefined2 *)((int)(undefined4 *)local_e + 0x16),10);
    if ((iVar11 == 0 && iVar13 == 0) || (*(int *)(iVar11 + 0x12) == 1)) {
      piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
      if (((((int *)piVar3)[1] != local_e._2_2_) || ((undefined4 *)*piVar3 != (undefined4 *)local_e)
          ) && ((uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10),
                iVar13 = (int)*(undefined4 *)(iVar9 + 0x1c), *(int *)(iVar13 + 6) != local_e._2_2_
                || ((undefined4 *)*(int *)(iVar13 + 4) != (undefined4 *)local_e)))) {
        FUN_227b_3327(iVar9,uVar12,(undefined4 *)local_e,local_e._2_2_);
      }
      piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
      if ((((int *)piVar3)[1] == local_e._2_2_) && ((undefined4 *)*piVar3 == (undefined4 *)local_e))
      {
        puVar4 = (undefined2 *)*(undefined4 *)(iVar9 + 0x1c);
        ((undefined2 *)puVar4)[1] = 0;
        *puVar4 = 0;
        uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
        iVar13 = (int)*(undefined4 *)(iVar9 + 0x1c);
        if ((*(int *)(iVar13 + 6) == local_e._2_2_) &&
           ((undefined4 *)*(int *)(iVar13 + 4) == (undefined4 *)local_e)) {
          uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
          iVar13 = (int)*(undefined4 *)(iVar9 + 0x1c);
          *(undefined2 *)(iVar13 + 6) = 0;
          *(undefined2 *)(iVar13 + 4) = 0;
        }
      }
      uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
      iVar13 = (int)*(undefined4 *)(iVar9 + 0x1c);
      iVar11 = *(int *)(iVar13 + 6);
      if ((iVar11 == local_e._2_2_) && ((undefined4 *)*(int *)(iVar13 + 4) == (undefined4 *)local_e)
         ) {
        uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
        iVar13 = (int)*(undefined4 *)(iVar9 + 0x1c);
        *(undefined2 *)(iVar13 + 6) = 0;
        *(undefined2 *)(iVar13 + 4) = 0;
      }
      *(undefined1 *)((int)(undefined4 *)local_e + 0xd) = *(undefined1 *)(iVar9 + 0x2b);
      *(undefined1 *)((int)(undefined4 *)local_e + 0xe) = *(undefined1 *)(iVar9 + 0x2c);
      local_a = local_e;
    }
    else {
      *(int *)(iVar11 + 0x12) = *(int *)(iVar11 + 0x12) + -1;
      puVar10 = (undefined4 *)FUN_227b_3d86((undefined4 *)local_e,local_e._2_2_);
      local_a = (undefined4 *)CONCAT22(iVar13,puVar10);
      *(undefined1 *)((int)puVar10 + 0xd) = *(undefined1 *)(iVar9 + 0x2b);
      *(undefined1 *)((int)puVar10 + 0xe) = *(undefined1 *)(iVar9 + 0x2c);
      iVar8 = iVar13;
      puVar6 = (undefined2 *)
               FUN_141d_2648(*(undefined2 *)(puVar10 + 5),*(undefined2 *)((int)puVar10 + 0x16),10);
      local_12 = (undefined2 *)CONCAT22(iVar8,puVar6);
      iVar11 = *(int *)((int)puVar10 + 0x16);
      if ((iVar11 == iVar8) && (*(undefined2 **)(puVar10 + 5) == puVar6)) {
        iVar11 = puVar6[1];
        uVar15 = *local_12;
        *(int *)((int)puVar10 + 0x16) = iVar11;
        *(undefined2 *)(puVar10 + 5) = uVar15;
      }
      FUN_227b_32c1(puVar6,iVar8);
      FUN_437f_0767(puVar6,iVar8);
    }
    iVar13 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)(iVar9 + 0x2b),
                           *(undefined1 *)(iVar9 + 0x2c));
    if (iVar13 != 0) {
      uVar12 = FUN_1f48_005f(iVar9,uVar12);
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9b7,
                    (char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar12,iVar11);
      uVar12 = FUN_1d01_05e5((undefined4 *)local_a,local_a._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar12,iVar11);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    FUN_3bd6_2453(iVar9,uVar12,(undefined4 *)local_a,local_a._2_2_,
                  *(undefined1 *)((int)*(undefined4 *)(iVar9 + 0x10) + 0x2b),
                  *(undefined1 *)((int)*(undefined4 *)(iVar9 + 0x10) + 0x2c));
    iVar13 = FUN_3bd6_2237(iVar9,uVar12);
    *(int *)(iVar9 + 0x24) = *(int *)(iVar9 + 0x24) + iVar13 / 2 + 1;
  }
  return 1;
}

