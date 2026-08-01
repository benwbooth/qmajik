/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_0539 at 1f48:0539
 * Census entries: 1758:0539
 */


undefined2 __cdecl16far FUN_1f48_0539(undefined4 param_1)

{
  undefined4 *puVar1;
  undefined2 in_DX;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined4 local_6;
  
  puVar1 = (undefined4 *)FUN_437f_000b(0x4fe3);
  local_6 = (undefined4 *)CONCAT22(in_DX,puVar1);
  *(undefined2 *)(puVar1 + 2) = 0x8092;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  *(uint *)((int)puVar1 + 0x12) = (uint)*(byte *)(iVar2 + 0x28);
  *(undefined2 *)((int)puVar1 + 0xe) = 0x3f3;
  *(undefined2 *)((int)puVar1 + 10) = DAT_5ca5_12df;
  *(undefined2 *)(puVar1 + 4) = DAT_5ca5_12dd;
  *(undefined2 *)(puVar1 + 3) = 0;
  uVar5 = *(undefined2 *)(iVar2 + 8);
  *(undefined2 *)((int)puVar1 + 2) = *(undefined2 *)(iVar2 + 10);
  *(undefined2 *)local_6 = uVar5;
  *(undefined2 *)((int)puVar1 + 6) = 0;
  *(undefined2 *)(puVar1 + 1) = 0;
  if (*(int *)(iVar2 + 8) != 0 || *(int *)(iVar2 + 10) != 0) {
    uVar5 = (undefined2)((ulong)*local_6 >> 0x10);
    iVar3 = (int)*local_6;
    *(undefined2 *)(iVar3 + 6) = in_DX;
    *(undefined2 *)(iVar3 + 4) = puVar1;
  }
  *(undefined2 *)(iVar2 + 10) = in_DX;
  *(undefined2 *)(iVar2 + 8) = puVar1;
  FUN_3f51_41f9(iVar2,uVar4,1);
  return 0;
}

