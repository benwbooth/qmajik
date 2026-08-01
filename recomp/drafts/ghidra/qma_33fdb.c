/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_07eb at 437f:07eb
 * Census entries: 3B8F:07EB
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_437f_07eb(void)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  int *piVar3;
  bool bVar4;
  undefined4 *puVar5;
  int iVar6;
  undefined4 *puVar7;
  undefined2 uVar8;
  undefined4 *local_e;
  int iStack_c;
  int iStack_8;
  undefined4 *local_6;
  int iStack_4;
  
  puVar1 = _DAT_613b_01d4;
  do {
    puVar5 = puVar1;
    local_e = (undefined4 *)puVar5;
    iStack_c = (int)((ulong)puVar5 >> 0x10);
    if (local_e == (undefined4 *)0x0 && iStack_c == 0) {
      return 0;
    }
    puVar1 = (undefined4 *)*puVar5;
    iVar6 = (int)puVar1;
    iStack_8 = (int)((ulong)puVar1 >> 0x10);
    bVar4 = false;
    puVar2 = DAT_5057_0131;
    while( true ) {
      local_6 = (undefined4 *)puVar2;
      iStack_4 = (int)((ulong)puVar2 >> 0x10);
      if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) break;
      if ((*(int *)(local_6 + 6) == iStack_c) &&
         ((undefined4 *)*(int *)((int)local_6 + 0x16) == local_e)) {
        bVar4 = true;
        break;
      }
      puVar2 = (undefined4 *)*puVar2;
    }
    if (!bVar4) {
      if ((iStack_c == DAT_613b_01d6) && (local_e == DAT_613b_01d4)) {
        _DAT_613b_01d4 = (undefined4 *)*puVar5;
        iVar6 = (int)((ulong)_DAT_613b_01d4 >> 0x10);
        puVar7 = (undefined4 *)_DAT_613b_01d4;
        if (puVar7 != (undefined4 *)0x0 || iVar6 != 0) {
          *(undefined2 *)((int)puVar7 + 6) = 0;
          *(undefined2 *)(puVar7 + 1) = 0;
        }
      }
      else {
        if (iVar6 != 0 || iStack_8 != 0) {
          uVar8 = *(undefined2 *)(local_e + 1);
          *(undefined2 *)(iVar6 + 6) = *(undefined2 *)((int)local_e + 6);
          *(undefined2 *)(iVar6 + 4) = uVar8;
        }
        piVar3 = (int *)local_e[1];
        ((int *)piVar3)[1] = iStack_8;
        *piVar3 = iVar6;
      }
      DAT_613b_01b6 = DAT_613b_01b6 + -1;
      iVar6 = DAT_613b_01d0._2_2_;
      puVar7 = (undefined4 *)DAT_613b_01d0;
      *(int *)((int)local_e + 2) = DAT_613b_01d0._2_2_;
      *(undefined4 **)puVar5 = puVar7;
      if (puVar7 != (undefined4 *)0x0 || iVar6 != 0) {
        uVar8 = (undefined2)((ulong)DAT_613b_01d0 >> 0x10);
        *(int *)((int)(undefined4 *)DAT_613b_01d0 + 6) = iStack_c;
        *(undefined4 **)((undefined4 *)DAT_613b_01d0 + 1) = local_e;
      }
      DAT_613b_01dc = DAT_613b_01dc + 1;
      DAT_613b_01d0 = puVar5;
    }
  } while( true );
}

