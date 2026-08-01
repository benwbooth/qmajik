/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_0693 at 4874:0693
 * Census entries: 4084:0693
 */


undefined2 __cdecl16far FUN_4874_0693(void)

{
  int iVar1;
  int *piVar2;
  undefined2 uVar3;
  int in_DX;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 unaff_SS;
  undefined4 local_1c;
  uint local_14;
  undefined1 local_12 [8];
  undefined2 local_a;
  undefined2 local_8;
  undefined2 local_6;
  undefined2 local_4;
  
  local_4 = 0x626a;
  local_6 = 0x1b9;
  piVar2 = (int *)FUN_4c8d_0247(0x1c9,0x626a,0x1d2,0x626a,0x4fe3);
  local_1c = (int *)CONCAT22(in_DX,piVar2);
  local_a = local_6;
  if (piVar2 != (int *)0x0 || in_DX != 0) {
    local_8 = 0x626a;
    local_a = 0x112;
    iVar4 = *local_1c;
    *local_1c = *local_1c + -1;
    if (SBORROW2(iVar4,1) == *local_1c < 0) {
      piVar2[6] = piVar2[6] + 1;
      local_14 = (uint)*(byte *)((int)*(undefined4 *)(piVar2 + 6) + -1);
    }
    else {
      local_14 = FUN_4cf5_00ec(piVar2,in_DX);
    }
    while (local_14 == 0x20) {
      local_14 = FUN_4cf5_010d(piVar2,in_DX);
    }
    iVar4 = 0;
    while (local_14 != 10) {
      local_12[iVar4] = (undefined1)local_14;
      iVar4 = iVar4 + 1;
      local_14 = FUN_4cf5_010d(piVar2,in_DX);
    }
    local_12[iVar4] = 0;
    uVar3 = FUN_4874_07d3(local_12);
    iVar4 = FUN_174e_0573(uVar3);
    for (iVar6 = 0; iVar6 < iVar4; iVar6 = iVar6 + 1) {
      iVar5 = 0;
      iVar1 = *local_1c;
      *local_1c = *local_1c + -1;
      if (SBORROW2(iVar1,1) == *local_1c < 0) {
        piVar2[6] = piVar2[6] + 1;
        local_14 = (uint)*(byte *)((int)*(undefined4 *)(piVar2 + 6) + -1);
      }
      else {
        local_14 = FUN_4cf5_00ec(piVar2,in_DX);
      }
      while (local_14 != 10) {
        *(undefined1 *)(iVar5 + 0x112) = (undefined1)local_14;
        iVar5 = iVar5 + 1;
        local_14 = FUN_4cf5_010d(piVar2,in_DX);
      }
      *(undefined1 *)(iVar5 + 0x112) = 0;
    }
    FUN_4874_08aa(0x112,0x626a);
    FUN_4d37_000c(piVar2,in_DX);
  }
  return local_a;
}

