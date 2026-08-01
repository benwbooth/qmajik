/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0424 at 437f:0424
 * Census entries: 3B8F:0424
 */


undefined2 * __cdecl16far FUN_437f_0424(void)

{
  int in_DX;
  int iVar1;
  undefined2 *puVar2;
  undefined2 uVar3;
  undefined4 local_a;
  
  if (DAT_613b_01c6 == 0) {
    puVar2 = (undefined2 *)FUN_2bbc_1433(0x40,0x4fe3);
    local_a = (undefined2 *)CONCAT22(in_DX,puVar2);
    if (in_DX == 0 && puVar2 == (undefined2 *)0x0) {
      FUN_174e_061e(0x2bbc,0x205,0x613b);
    }
  }
  else {
    local_a = (undefined2 *)*(undefined4 *)(DAT_613b_01c6 * 4 + 0x22);
    iVar1 = DAT_613b_01c6 * 4;
    *(undefined2 *)(iVar1 + 0x24) = 0;
    *(undefined2 *)(iVar1 + 0x22) = 0;
    DAT_613b_01c6 = DAT_613b_01c6 + -1;
  }
  uVar3 = (undefined2)((ulong)local_a >> 0x10);
  puVar2 = (undefined2 *)local_a;
  puVar2[1] = 0;
  *local_a = 0;
  puVar2[3] = 0;
  puVar2[2] = 0;
  puVar2[5] = 0;
  puVar2[4] = 0;
  puVar2[7] = 0;
  puVar2[6] = 0;
  puVar2[9] = 0;
  puVar2[8] = 0;
  puVar2[0xb] = 0;
  puVar2[10] = 0;
  puVar2[0xd] = 0;
  puVar2[0xc] = 0;
  puVar2[0xf] = 0;
  puVar2[0xe] = 0;
  puVar2[0x11] = 0;
  puVar2[0x10] = 0;
  puVar2[0x13] = 0;
  puVar2[0x12] = 0;
  puVar2[0x15] = 0;
  puVar2[0x14] = 0;
  puVar2[0x17] = 0;
  puVar2[0x16] = 0;
  puVar2[0x19] = 0;
  puVar2[0x18] = 0;
  puVar2[0x1b] = 0;
  puVar2[0x1a] = 0;
  puVar2[0x1d] = 0;
  puVar2[0x1c] = 0;
  puVar2[0x1f] = 0;
  puVar2[0x1e] = 0;
  return puVar2;
}

