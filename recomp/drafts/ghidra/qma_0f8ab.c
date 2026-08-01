/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_042b at 1f48:042b
 * Census entries: 1758:042B
 */


undefined2 __cdecl16far FUN_1f48_042b(undefined4 param_1,uint *param_2,undefined2 param_3)

{
  undefined4 *puVar1;
  undefined2 in_DX;
  uint *puVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined4 local_6;
  
  puVar1 = (undefined4 *)FUN_437f_000b(0x4fe3);
  local_6 = (undefined4 *)CONCAT22(in_DX,puVar1);
  *(uint *)(puVar1 + 2) = *param_2;
  *(undefined2 *)((int)puVar1 + 0x12) = param_3;
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  puVar2 = (uint *)param_2;
  *(uint *)((int)puVar1 + 0xe) = puVar2[2];
  if (puVar2[1] == 0) {
    if ((*param_2 & 0x8000) != 0) {
      *(undefined2 *)((int)puVar1 + 10) = *(undefined2 *)((*param_2 & 0x7fff) * 0x21 + 0xd);
    }
  }
  else {
    *(uint *)((int)puVar1 + 10) = puVar2[1];
  }
  if ((*param_2 & 0x8000) == 0) {
    *(undefined2 *)(puVar1 + 4) = 0;
  }
  else {
    *(undefined2 *)(puVar1 + 4) = *(undefined2 *)((*param_2 & 0x7fff) * 0x21 + 0xb);
  }
  *(undefined2 *)(puVar1 + 3) = 0;
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  uVar5 = *(undefined2 *)(iVar3 + 8);
  *(undefined2 *)((int)puVar1 + 2) = *(undefined2 *)(iVar3 + 10);
  *(undefined2 *)local_6 = uVar5;
  *(undefined2 *)((int)puVar1 + 6) = 0;
  *(undefined2 *)(puVar1 + 1) = 0;
  if (*(int *)(iVar3 + 8) != 0 || *(int *)(iVar3 + 10) != 0) {
    uVar5 = (undefined2)((ulong)*local_6 >> 0x10);
    iVar4 = (int)*local_6;
    *(undefined2 *)(iVar4 + 6) = in_DX;
    *(undefined2 *)(iVar4 + 4) = puVar1;
  }
  *(undefined2 *)(iVar3 + 10) = in_DX;
  *(undefined2 *)(iVar3 + 8) = puVar1;
  return 0;
}

