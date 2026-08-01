/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0342 at 437f:0342
 * Census entries: 3B8F:0342
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * __cdecl16far FUN_437f_0342(void)

{
  int in_DX;
  undefined4 *puVar1;
  int iVar2;
  undefined2 uVar3;
  undefined4 local_a;
  
  if (DAT_613b_01c2 == (undefined4 *)0x0 && DAT_613b_01c4 == 0) {
    FUN_437f_0917(0x4fe3);
    if (DAT_613b_01c2 == (undefined4 *)0x0 && DAT_613b_01c4 == 0) {
      puVar1 = (undefined4 *)FUN_2bbc_1433(0x18);
      local_a = (undefined4 *)CONCAT22(in_DX,puVar1);
      if (puVar1 == (undefined4 *)0x0 && in_DX == 0) {
        FUN_174e_061e(0x2bbc,0x1fb,0x613b);
      }
      else {
        DAT_613b_01b4 = DAT_613b_01b4 + 1;
      }
      goto LAB_437f_03ba;
    }
  }
  local_a = _DAT_613b_01c2;
  _DAT_613b_01c2 = (undefined4 *)*_DAT_613b_01c2;
  iVar2 = (int)((ulong)_DAT_613b_01c2 >> 0x10);
  puVar1 = (undefined4 *)_DAT_613b_01c2;
  if (puVar1 != (undefined4 *)0x0 || iVar2 != 0) {
    *(undefined2 *)((int)puVar1 + 6) = 0;
    *(undefined2 *)(puVar1 + 1) = 0;
  }
  DAT_613b_01da = DAT_613b_01da + -1;
LAB_437f_03ba:
  uVar3 = (undefined2)((ulong)local_a >> 0x10);
  puVar1 = (undefined4 *)local_a;
  *(undefined2 *)((int)puVar1 + 2) = 0;
  *(undefined2 *)local_a = 0;
  *(undefined2 *)((int)puVar1 + 6) = 0;
  *(undefined2 *)(puVar1 + 1) = 0;
  *(undefined2 *)(puVar1 + 2) = 0;
  *(undefined1 *)(undefined2 *)((int)puVar1 + 10) = 0;
  *(undefined1 *)((int)puVar1 + 0xb) = 0;
  *(undefined1 *)(puVar1 + 3) = 0;
  *(undefined1 *)((int)puVar1 + 0xd) = 0;
  *(undefined1 *)(undefined2 *)((int)puVar1 + 0xe) = 0;
  *(undefined1 *)((int)puVar1 + 0xf) = 0;
  *(undefined2 *)(puVar1 + 4) = 0;
  *(undefined1 *)(undefined2 *)((int)puVar1 + 0x12) = 0;
  *(undefined1 *)((int)puVar1 + 0x13) = 0;
  *(undefined2 *)((int)puVar1 + 0x16) = 0;
  *(undefined2 *)(puVar1 + 5) = 0;
  return puVar1;
}

