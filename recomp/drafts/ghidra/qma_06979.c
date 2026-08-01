/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_27a9 at 141d:27a9
 * Census entries: 0C2D:27A9
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * __cdecl16far FUN_141d_27a9(void)

{
  undefined4 *puVar1;
  int in_DX;
  undefined4 *puVar2;
  undefined2 uVar3;
  undefined4 *local_a;
  undefined4 local_6;
  
  if (DAT_5057_0123 == (undefined4 *)0x0 && DAT_5057_0125 == 0) {
    local_a = (undefined4 *)FUN_2bbc_1433(0x1c,0x4fe3);
    if (in_DX == 0 && local_a == (undefined4 *)0x0) {
      FUN_174e_061e(0x2bbc,0x461,(char *)s_broad_sword_50ae_43a2 + 5);
    }
    local_6 = (undefined4 *)CONCAT22(in_DX,local_a);
    puVar1 = _DAT_5057_0123;
  }
  else {
    local_6 = _DAT_5057_0123;
    DAT_5057_00fe = DAT_5057_00fe + -1;
    puVar1 = (undefined4 *)*_DAT_5057_0123;
    local_a = DAT_5057_0123;
  }
  _DAT_5057_0123 = puVar1;
  uVar3 = (undefined2)((ulong)local_6 >> 0x10);
  puVar2 = (undefined4 *)local_6;
  *(undefined2 *)((int)puVar2 + 2) = 0;
  *(undefined2 *)local_6 = 0;
  *(undefined2 *)((int)puVar2 + 6) = 0;
  *(undefined2 *)(puVar2 + 1) = 0;
  *(undefined2 *)(puVar2 + 2) = 0;
  *(undefined2 *)((int)puVar2 + 10) = 0;
  *(undefined2 *)(puVar2 + 3) = 0;
  *(undefined2 *)(puVar2 + 4) = 0;
  *(undefined2 *)((int)puVar2 + 0xe) = 0;
  *(undefined2 *)(puVar2 + 5) = 0;
  *(undefined2 *)((int)puVar2 + 0x12) = 0;
  *(undefined2 *)(puVar2 + 6) = 0;
  *(undefined2 *)((int)puVar2 + 0x16) = 0;
  *(undefined2 *)((int)puVar2 + 0x1a) = 0;
  return local_a;
}

