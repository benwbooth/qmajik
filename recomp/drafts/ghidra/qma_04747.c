/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_0577 at 141d:0577
 * Census entries: 0C2D:0577
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_141d_0577(int param_1)

{
  int *piVar1;
  char *pcVar2;
  undefined2 *puVar3;
  undefined4 uVar4;
  undefined4 *puVar5;
  undefined1 uVar6;
  int iVar7;
  undefined4 *puVar8;
  uint in_DX;
  uint uVar9;
  undefined2 extraout_DX;
  int iVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined4 uVar13;
  long lVar14;
  undefined2 uVar15;
  undefined4 *local_10;
  uint uStack_e;
  undefined4 local_c;
  undefined4 *local_8;
  int local_4;
  
  uVar15 = 0x4fe3;
  local_4 = 0;
  puVar5 = DAT_5057_013f;
  do {
    while( true ) {
      local_10 = (undefined4 *)puVar5;
      uStack_e = (uint)((ulong)puVar5 >> 0x10);
      if (local_10 == (undefined4 *)0x0 && uStack_e == 0) {
        return 0;
      }
      if (*(int *)(local_10 + 9) == param_1) break;
      puVar5 = (undefined4 *)*puVar5;
    }
    iVar10 = 0;
    DAT_5057_0135._0_2_ = local_10;
    DAT_5057_0135._2_2_ = uStack_e;
    iVar7 = FUN_174e_0573(10,uVar15);
    if (iVar7 < 2) {
      piVar1 = (int *)((int)local_10[5] + 0x10);
      *piVar1 = *piVar1 + *(byte *)((int)local_10[5] + 8) / 6 + 1;
      if (*(int *)((int)local_10[5] + 0xe) < *(int *)((int)local_10[5] + 0x10)) {
        uVar11 = *(undefined2 *)((int)local_10[5] + 0xe);
      }
      else {
        uVar11 = *(undefined2 *)((int)local_10[5] + 0x10);
      }
      *(undefined2 *)((int)local_10[5] + 0x10) = uVar11;
      in_DX = uStack_e;
      if ((uStack_e == DAT_5057_0145) && (local_10 == DAT_5057_0143)) {
        FUN_4874_0143(local_10,uStack_e);
      }
    }
    iVar7 = FUN_174e_0573(10,uVar15);
    if (iVar7 < 2) {
      pcVar2 = (char *)((int)local_10[5] + 0x13);
      *pcVar2 = *pcVar2 + *(byte *)((int)local_10[5] + 9) / 6 + 1;
      if (*(byte *)((int)local_10[5] + 0x12) < *(byte *)((int)local_10[5] + 0x13)) {
        uVar6 = *(undefined1 *)((int)local_10[5] + 0x12);
      }
      else {
        uVar6 = *(undefined1 *)((int)local_10[5] + 0x13);
      }
      *(undefined1 *)((int)local_10[5] + 0x13) = uVar6;
      in_DX = uStack_e;
      if ((uStack_e == DAT_5057_0145) && (local_10 == DAT_5057_0143)) {
        FUN_4874_03e8(local_10,uStack_e);
      }
    }
    iVar7 = *(int *)((int)((undefined4 *)_DAT_5057_0143)[5] + 0x10);
    puVar8 = (undefined4 *)
             FUN_141d_2693(*(undefined2 *)(local_10 + 2),*(undefined2 *)((int)local_10 + 10),0x3fe);
    local_c = (undefined4 *)CONCAT22(in_DX,puVar8);
    in_DX = in_DX | (uint)puVar8;
    lVar14 = (ulong)in_DX << 0x10;
    if (in_DX != 0) {
      do {
        lVar14 = CONCAT22(in_DX,iVar10);
        uVar11 = (undefined2)((ulong)local_c >> 0x10);
        puVar8 = (undefined4 *)local_c;
        local_8 = local_c;
        while ((*(uint *)((undefined4 *)local_8 + 3) & 1) != 0) {
          local_8 = (undefined4 *)*local_8;
        }
        uVar13 = *local_8;
        if ((*(int *)((int)puVar8 + 10) != 0) &&
           (puVar3 = (undefined2 *)(*(int *)((int)puVar8 + 10) * 4 + 0x16d1),
           lVar14 = (*(code *)*puVar3)(0x141d,local_10,uStack_e,puVar8,uVar11), (int)lVar14 != 0))
        break;
        in_DX = (uint)((ulong)lVar14 >> 0x10);
        iVar10 = (int)lVar14;
        if ((iVar10 != 0) && (*(int *)(puVar8 + 3) != 0x80)) {
          FUN_141d_2a22(local_10,uStack_e,puVar8,uVar11);
        }
        puVar8 = (undefined4 *)FUN_141d_2693((int)uVar13,(int)((ulong)uVar13 >> 0x10),0x3fe);
        lVar14 = CONCAT22(in_DX,iVar10);
        local_c = (undefined4 *)CONCAT22(in_DX,puVar8);
      } while (puVar8 != (undefined4 *)0x0 || in_DX != 0);
    }
    uVar9 = (uint)((ulong)lVar14 >> 0x10);
    uVar13 = CONCAT22(uVar9,local_4);
    if ((int)lVar14 == 0) {
      puVar8 = (undefined4 *)
               FUN_141d_2693(*(undefined2 *)(local_10 + 2),*(undefined2 *)((int)local_10 + 10),0x414
                            );
      local_c = (undefined4 *)CONCAT22(uVar9,puVar8);
      uVar9 = uVar9 | (uint)puVar8;
      uVar13 = CONCAT22(uVar9,local_4);
      if (uVar9 == 0) {
        if ((*(byte *)((int)local_10 + 0x2d) & 4) == 0) {
          if ((uStack_e == DAT_5057_0145) && (local_10 == DAT_5057_0143)) {
            uVar13 = FUN_141d_1c36(0x141d,local_10,uStack_e);
          }
          else {
            uVar9 = uStack_e;
            FUN_141d_1429(local_10,uStack_e);
            uVar13 = CONCAT22(uVar9,local_4);
          }
          uVar11 = (undefined2)((ulong)uVar13 >> 0x10);
          local_4 = (int)uVar13;
          uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
          uVar4 = ((undefined4 *)_DAT_5057_0143)[5];
          if (*(int *)((int)uVar4 + 0x10) != iVar7) {
            FUN_4874_0143((undefined4 *)_DAT_5057_0143,uVar12);
            uVar13 = CONCAT22(uVar11,local_4);
            iVar7 = *(int *)((int)((undefined4 *)_DAT_5057_0143)[5] + 0x10);
          }
        }
        else if (*(int *)(local_10 + 8) != 0 || *(int *)((int)local_10 + 0x22) != 0) {
          puVar3 = (undefined2 *)(*(int *)((int)local_10[8] + 0xc) * 4 + 0x16d1);
          (*(code *)*puVar3)(0x141d,local_10,uStack_e);
          uVar13 = CONCAT22(extraout_DX,local_4);
        }
      }
      else {
        lVar14 = (ulong)uVar9 << 0x10;
        if (((*(byte *)((int)local_10 + 0x2d) & 4) != 0) &&
           (lVar14 = (ulong)uVar9 << 0x10,
           *(int *)(local_10 + 8) != 0 || *(int *)((int)local_10 + 0x22) != 0)) {
          puVar3 = (undefined2 *)(*(int *)((int)local_10[8] + 0xc) * 4 + 0x16d1);
          lVar14 = (*(code *)*puVar3)(0x141d,local_10,uStack_e);
        }
        do {
          uVar13 = CONCAT22((int)((ulong)lVar14 >> 0x10),local_4);
          if ((int)lVar14 != 0) break;
          uVar4 = *local_c;
          uVar11 = (undefined2)((ulong)local_c >> 0x10);
          puVar8 = (undefined4 *)local_c;
          if (*(int *)((int)puVar8 + 10) != 0) {
            puVar3 = (undefined2 *)(*(int *)((int)puVar8 + 10) * 4 + 0x16d1);
            lVar14 = (*(code *)*puVar3)(0x141d,local_10,uStack_e,puVar8,uVar11);
            uVar13 = CONCAT22((int)((ulong)lVar14 >> 0x10),local_4);
            if ((int)lVar14 != 0) break;
          }
          iVar10 = (int)((ulong)lVar14 >> 0x10);
          puVar8 = (undefined4 *)FUN_141d_2693((int)uVar4,(int)((ulong)uVar4 >> 0x10),0x414);
          uVar13 = CONCAT22(iVar10,local_4);
          local_c = (undefined4 *)CONCAT22(iVar10,puVar8);
          lVar14 = CONCAT22(iVar10,(int)lVar14);
        } while (puVar8 != (undefined4 *)0x0 || iVar10 != 0);
      }
      uVar11 = (undefined2)((ulong)uVar13 >> 0x10);
      local_4 = (int)uVar13;
      uVar12 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      uVar4 = ((undefined4 *)_DAT_5057_0143)[5];
      if (*(int *)((int)uVar4 + 0x10) != iVar7) {
        FUN_4874_0143((undefined4 *)_DAT_5057_0143,uVar12);
        uVar13 = CONCAT22(uVar11,local_4);
      }
    }
    in_DX = (uint)((ulong)uVar13 >> 0x10);
    local_4 = (int)uVar13;
    puVar5 = DAT_5057_013f;
    if ((((local_10 != (undefined4 *)0x0 || uStack_e != 0) && (local_4 == 0)) &&
        ((*(byte *)((int)local_10 + 0x2d) & 0x80) == 0)) && (*(int *)(local_10 + 9) == param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x16d,(char *)s_broad_sword_50ae_43a2 + 5);
    }
  } while( true );
}

