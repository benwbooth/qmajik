/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_38da at 3f51:38da
 * Census entries: 3761:38DA
 */


void FUN_3f51_38da(undefined2 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  int *piVar3;
  undefined2 *puVar4;
  uint uVar5;
  int *piVar6;
  undefined4 *puVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  int iVar13;
  undefined2 uVar14;
  undefined2 uVar15;
  undefined4 *puStack0008;
  int iStack000a;
  undefined2 uVar16;
  undefined4 *local_16;
  undefined4 local_12;
  int local_e;
  undefined4 *local_a;
  int iStack_8;
  
  uVar16 = 0x4fe3;
  uVar14 = (undefined2)((ulong)param_2 >> 0x10);
  iVar11 = (int)param_2;
  uVar1 = *(undefined4 *)((uint)*(byte *)(iVar11 + 0x27) * 0xc + 0x3144);
  uVar15 = (undefined2)((ulong)uVar1 >> 0x10);
  iVar12 = 0;
  iVar13 = (int)uVar1 + (uint)*(byte *)(iVar11 + 0x26) * 0x32;
  FUN_227b_0076(0x4fe3);
  local_16 = (undefined4 *)FUN_2721_000d(iVar11,uVar14);
  if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x4ab,0x60d9);
  }
  if (1 < DAT_5a14_0ec4) {
    local_16 = (undefined4 *)FUN_227b_0453(0x4c0,0x60d9,0);
  }
  if (local_16 != (undefined4 *)0x0 || iVar12 != 0) {
    if ((*(uint *)(iVar13 + 0x2e) & 8) == 0) {
      uVar5 = *(uint *)(local_16 + 4) & 0x80;
    }
    else {
      uVar5 = *(uint *)(local_16 + 4) & 0x40;
    }
    if (uVar5 == 0) {
LAB_3f51_3afb:
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x4d6,0x60d9);
    }
    iVar8 = iVar12;
    FUN_227b_0076(uVar16);
    local_e = FUN_2721_00d9(local_16,iVar12);
    if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x31e,0x60d9);
    }
    if (1 < DAT_5a14_0ec4) {
      local_e = FUN_227b_0453(0x4f2,0x60d9,0);
    }
    if (local_e != 0 || iVar8 != 0) {
      iVar9 = iVar8;
      FUN_227b_0076();
      puVar2 = (undefined4 *)*(undefined4 *)(local_e + 0x14);
      while( true ) {
        puStack0008 = (undefined4 *)puVar2;
        iStack000a = (int)((ulong)puVar2 >> 0x10);
        if (puStack0008 == (undefined4 *)0x0 && iStack000a == 0) break;
        if ((*(uint *)(puStack0008 + 2) & 0x8000) != 0) {
          FUN_227b_00cb(puStack0008,iStack000a,0,0);
        }
        puVar2 = (undefined4 *)*puVar2;
      }
      piVar6 = (int *)FUN_227b_086f(0x341,0x60d9,0);
      _puStack0008 = (int *)CONCAT22(iVar9,piVar6);
      if (piVar6 != (int *)0x0 || iVar9 != 0) {
        iVar10 = iVar9;
        FUN_227b_0076();
        FUN_2721_000d(iVar11,uVar14);
        if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x2f8,0x60d9);
        }
        if (DAT_5a14_0ec4 == 1) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x4fe,0x60d9);
        }
        puVar7 = (undefined4 *)FUN_227b_0453(0x516,0x60d9,0);
        local_12 = (undefined4 *)CONCAT22(iVar10,puVar7);
        if (puVar7 != (undefined4 *)0x0 || iVar10 != 0) {
          if ((*(uint *)(iVar13 + 0x2e) & 8) == 0) {
            uVar5 = *(uint *)(puVar7 + 4) & 0x80;
          }
          else {
            uVar5 = *(uint *)(puVar7 + 4) & 0x40;
          }
          if (uVar5 != 0) {
            if ((iVar10 == iVar12) && (puVar7 == local_16)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x52a,0x60d9);
            }
            for (iVar13 = 0; iVar13 < (int)(uint)*(byte *)((piVar6[4] & 0x7fffU) * 0x21 + 2);
                iVar13 = iVar13 + 1) {
              local_12 = (undefined4 *)*local_12;
            }
            uVar15 = (undefined2)((ulong)local_12 >> 0x10);
            puVar7 = (undefined4 *)local_12;
            puVar2 = (undefined4 *)puVar7[5];
            while( true ) {
              local_a = (undefined4 *)puVar2;
              iStack_8 = (int)((ulong)puVar2 >> 0x10);
              if ((local_a == (undefined4 *)0x0 && iStack_8 == 0) ||
                 (((*(uint *)(local_a + 2) & 0x8000) != 0 && (piVar6[4] <= *(int *)(local_a + 2)))))
              break;
              puVar2 = (undefined4 *)*puVar2;
            }
            if ((*(int *)(local_e + 0x16) == iVar9) &&
               ((int *)*(undefined2 *)(local_e + 0x14) == piVar6)) {
              iVar13 = *_puStack0008;
              *(int *)(local_e + 0x16) = piVar6[1];
              *(int *)(local_e + 0x14) = iVar13;
            }
            if (piVar6[2] != 0 || piVar6[3] != 0) {
              iVar13 = *_puStack0008;
              piVar3 = *(int **)(piVar6 + 2);
              ((int *)piVar3)[1] = piVar6[1];
              *piVar3 = iVar13;
            }
            if (*_puStack0008 != 0 || piVar6[1] != 0) {
              iVar13 = piVar6[2];
              uVar14 = (undefined2)((ulong)*(undefined4 *)_puStack0008 >> 0x10);
              iVar12 = (int)*(undefined4 *)_puStack0008;
              *(int *)(iVar12 + 6) = piVar6[3];
              *(int *)(iVar12 + 4) = iVar13;
            }
            piVar6[3] = 0;
            piVar6[2] = 0;
            piVar6[1] = 0;
            *_puStack0008 = 0;
            if (local_a == (undefined4 *)0x0 && iStack_8 == 0) {
              FUN_1d01_1e0b(puVar7 + 5,uVar15,piVar6,iVar9,0);
            }
            else {
              if (*(int *)(local_a + 2) == piVar6[4]) {
                    /* WARNING: Subroutine does not return */
                FUN_174e_030b(0x55c,0x60d9);
              }
              if ((*(int *)((int)puVar7 + 0x16) == iStack_8) &&
                 (*(undefined4 **)(puVar7 + 5) == local_a)) {
                *(int *)((int)puVar7 + 0x16) = iVar9;
                *(int **)(puVar7 + 5) = piVar6;
              }
              iVar13 = *(int *)(local_a + 1);
              piVar6[3] = *(int *)((int)local_a + 6);
              piVar6[2] = iVar13;
              if (*(int *)(local_a + 1) != 0 || *(int *)((int)local_a + 6) != 0) {
                puVar4 = (undefined2 *)local_a[1];
                ((undefined2 *)puVar4)[1] = iVar9;
                *puVar4 = piVar6;
              }
              piVar6[1] = iStack_8;
              *_puStack0008 = (int)local_a;
              *(int *)((int)local_a + 6) = iVar9;
              *(int **)(local_a + 1) = piVar6;
            }
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x54a,0x60d9);
          }
          goto LAB_3f51_3afb;
        }
      }
    }
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x319,0x60d9);
}

