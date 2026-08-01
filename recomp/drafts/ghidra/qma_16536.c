/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_3d86 at 227b:3d86
 * Census entries: 1A8B:3D86
 */


undefined2 * __cdecl16far FUN_227b_3d86(undefined4 param_1)

{
  undefined4 *puVar1;
  undefined2 *puVar2;
  undefined4 *puVar3;
  undefined2 in_DX;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined4 local_e;
  undefined4 *local_a;
  int iStack_8;
  undefined4 local_6;
  
  puVar2 = (undefined2 *)FUN_437f_0342(0x4fe3);
  local_e = (undefined2 *)CONCAT22(in_DX,puVar2);
  puVar2[1] = 0;
  *local_e = 0;
  puVar2[3] = 0;
  puVar2[2] = 0;
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  puVar2[4] = *(undefined2 *)(iVar4 + 8);
  *(undefined1 *)(puVar2 + 5) = *(undefined1 *)(iVar4 + 10);
  *(undefined1 *)((int)puVar2 + 0xb) = *(undefined1 *)(iVar4 + 0xb);
  *(undefined1 *)(puVar2 + 6) = *(undefined1 *)(iVar4 + 0xc);
  *(undefined1 *)((int)puVar2 + 0xd) = *(undefined1 *)(iVar4 + 0xd);
  *(undefined1 *)(puVar2 + 7) = *(undefined1 *)(iVar4 + 0xe);
  *(undefined1 *)((int)puVar2 + 0xf) = *(undefined1 *)(iVar4 + 0xf);
  puVar2[8] = *(undefined2 *)(iVar4 + 0x10);
  *(undefined1 *)(puVar2 + 9) = *(undefined1 *)(iVar4 + 0x12);
  *(undefined1 *)((int)puVar2 + 0x13) = *(undefined1 *)(iVar4 + 0x13);
  puVar1 = (undefined4 *)*(undefined4 *)(iVar4 + 0x14);
  uVar5 = in_DX;
  for (; local_a = (undefined4 *)puVar1, iStack_8 = (int)((ulong)puVar1 >> 0x10),
      local_a != (undefined4 *)0x0 || iStack_8 != 0; puVar1 = (undefined4 *)*puVar1) {
    puVar3 = (undefined4 *)FUN_437f_000b();
    local_6 = (undefined4 *)CONCAT22(uVar5,puVar3);
    uVar6 = puVar2[10];
    *(undefined2 *)((int)puVar3 + 2) = puVar2[0xb];
    *(undefined2 *)local_6 = uVar6;
    if (puVar2[10] != 0 || puVar2[0xb] != 0) {
      uVar6 = (undefined2)((ulong)*local_6 >> 0x10);
      iVar4 = (int)*local_6;
      *(undefined2 *)(iVar4 + 6) = uVar5;
      *(undefined2 *)(iVar4 + 4) = puVar3;
    }
    puVar2[0xb] = uVar5;
    puVar2[10] = puVar3;
    *(undefined2 *)((int)puVar3 + 6) = 0;
    *(undefined2 *)(puVar3 + 1) = 0;
    *(undefined2 *)(puVar3 + 2) = *(undefined2 *)(local_a + 2);
    *(undefined2 *)((int)puVar3 + 10) = *(undefined2 *)((int)local_a + 10);
    *(undefined2 *)(puVar3 + 3) = *(undefined2 *)(local_a + 3);
    *(undefined2 *)((int)puVar3 + 0xe) = *(undefined2 *)((int)local_a + 0xe);
    *(undefined2 *)(puVar3 + 4) = *(undefined2 *)(local_a + 4);
    *(undefined2 *)((int)puVar3 + 0x12) = *(undefined2 *)((int)local_a + 0x12);
  }
  return puVar2;
}

