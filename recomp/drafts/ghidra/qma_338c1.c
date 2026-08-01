/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_00d1 at 437f:00d1
 * Census entries: 3B8F:00D1
 */


undefined4 * __cdecl16far FUN_437f_00d1(void)

{
  int iVar1;
  int in_DX;
  undefined4 *puVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined4 *local_e;
  undefined4 *local_6;
  
  if ((undefined4 *)DAT_613b_01d0 == (undefined4 *)0x0 && DAT_613b_01d0._2_2_ == 0) {
    FUN_437f_07eb(0x4fe3);
    if ((undefined4 *)DAT_613b_01d0 == (undefined4 *)0x0 && DAT_613b_01d0._2_2_ == 0) {
      local_e = (undefined4 *)FUN_2bbc_1433(0x31);
      if (local_e == (undefined4 *)0x0 && in_DX == 0) {
        FUN_174e_061e(0x2bbc,0x1e9,0x613b);
      }
      else {
        iVar3 = in_DX;
        iVar1 = FUN_2bbc_1433(0x1c);
        if (iVar1 == 0 && iVar3 == 0) {
          FUN_174e_061e(0x2bbc,0x1f2,0x613b);
        }
        local_6 = (undefined4 *)CONCAT22(in_DX,local_e);
        *(int *)((int)local_e + 0x16) = iVar3;
        *(int *)(local_e + 5) = iVar1;
        DAT_613b_01b8 = DAT_613b_01b8 + 1;
      }
      goto LAB_437f_0189;
    }
  }
  local_6 = DAT_613b_01d0;
  local_e = (undefined4 *)DAT_613b_01d0;
  DAT_613b_01d0 = (undefined4 *)*DAT_613b_01d0;
  iVar3 = (int)((ulong)DAT_613b_01d0 >> 0x10);
  puVar2 = (undefined4 *)DAT_613b_01d0;
  if (puVar2 != (undefined4 *)0x0 || iVar3 != 0) {
    *(undefined2 *)((int)puVar2 + 6) = 0;
    *(undefined2 *)(puVar2 + 1) = 0;
  }
  DAT_613b_01dc = DAT_613b_01dc + -1;
LAB_437f_0189:
  uVar4 = (undefined2)((ulong)local_6 >> 0x10);
  puVar2 = (undefined4 *)local_6;
  *(undefined2 *)((int)puVar2 + 2) = 0;
  *(undefined2 *)local_6 = 0;
  *(undefined2 *)((int)puVar2 + 6) = 0;
  *(undefined2 *)(puVar2 + 1) = 0;
  *(undefined2 *)((int)puVar2 + 10) = 0;
  *(undefined2 *)(puVar2 + 2) = 0;
  *(undefined2 *)(puVar2 + 9) = 0;
  *(undefined1 *)(undefined2 *)((int)puVar2 + 0x26) = 0;
  *(undefined1 *)(puVar2 + 10) = 0;
  *(undefined1 *)((int)puVar2 + 0x29) = 0;
  *(undefined1 *)(undefined2 *)((int)puVar2 + 0x2e) = 0;
  *(undefined1 *)((int)puVar2 + 0x2b) = 0;
  *(undefined1 *)(puVar2 + 0xb) = 0;
  *(undefined2 *)((int)puVar2 + 0xe) = 0;
  *(undefined2 *)(puVar2 + 3) = 0;
  *(undefined2 *)((int)puVar2 + 0x12) = 0;
  *(undefined2 *)(puVar2 + 4) = 0;
  *(undefined2 *)((int)puVar2 + 0x1a) = 0;
  *(undefined2 *)(puVar2 + 6) = 0;
  *(undefined2 *)((int)puVar2 + 0x1e) = 0;
  *(undefined2 *)(puVar2 + 7) = 0;
  *(undefined2 *)((int)puVar2 + 0x22) = 0;
  *(undefined2 *)(puVar2 + 8) = 0;
  *(undefined1 *)((int)puVar2 + 0x2d) = 0;
  *(undefined1 *)((int)puVar2 + 0x2f) = 0;
  *(undefined1 *)(puVar2 + 0xc) = 0;
  *(undefined1 *)puVar2[5] = 0;
  *(undefined1 *)((int)puVar2[5] + 1) = 0;
  *(undefined1 *)((int)puVar2[5] + 2) = 0;
  *(undefined1 *)((int)puVar2[5] + 3) = 0;
  *(undefined1 *)((int)puVar2[5] + 4) = 0;
  *(undefined1 *)((int)puVar2[5] + 5) = 0;
  *(undefined1 *)((int)puVar2[5] + 6) = 0;
  *(undefined1 *)((int)puVar2[5] + 7) = 0;
  *(undefined1 *)((int)puVar2[5] + 8) = 0;
  *(undefined1 *)((int)puVar2[5] + 9) = 0;
  *(undefined1 *)((int)puVar2[5] + 10) = 0;
  *(undefined1 *)((int)puVar2[5] + 0xb) = 0;
  *(undefined1 *)((int)puVar2[5] + 0xc) = 0;
  *(undefined1 *)((int)puVar2[5] + 0xd) = 0;
  *(undefined2 *)((int)puVar2[5] + 0xe) = 0;
  *(undefined2 *)((int)puVar2[5] + 0x10) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x12) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x13) = 0;
  uVar5 = (undefined2)((ulong)puVar2[5] >> 0x10);
  iVar3 = (int)puVar2[5];
  *(undefined2 *)(iVar3 + 0x16) = 0;
  *(undefined2 *)(iVar3 + 0x14) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x19) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x18) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x1a) = 0;
  *(undefined1 *)((int)puVar2[5] + 0x1b) = 0;
  return local_e;
}

