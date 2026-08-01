/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_04ea at 44f9:04ea
 * Census entries: 3D09:04EA
 */


int __cdecl16far FUN_44f9_04ea(undefined4 param_1)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  
  uVar9 = 0x4fe3;
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  iVar3 = FUN_3bd6_2296(iVar4,uVar7,0x41e,*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x14) + 7),
                        0x4fe3);
  if (iVar3 < 0xb) {
    iVar3 = 1;
  }
  else if (iVar3 < 0x12) {
    iVar3 = 2;
  }
  else if (iVar3 < 0x19) {
    iVar3 = 3;
  }
  else if (iVar3 < 0x20) {
    iVar3 = 4;
  }
  else {
    iVar3 = 5;
  }
  uVar6 = 0;
  if (*(int *)(iVar4 + 0x1c) != 0 || *(int *)(iVar4 + 0x1e) != 0) {
    piVar1 = (int *)*(undefined4 *)(iVar4 + 0x1c);
    if ((*piVar1 != 0 || ((int *)piVar1)[1] != 0) &&
       (uVar6 = (uint)*(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar4 + 0x1c) + 0xc), uVar6 == 0
       )) {
      uVar6 = 10;
    }
    uVar8 = (undefined2)((ulong)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
    iVar5 = (int)*(undefined4 *)(iVar4 + 0x1c);
    if (*(int *)(iVar5 + 4) != 0 || *(int *)(iVar5 + 6) != 0) {
      uVar8 = (undefined2)((ulong)*(undefined4 *)(iVar4 + 0x1c) >> 0x10);
      iVar5 = (int)*(undefined4 *)(iVar4 + 0x1c);
      piVar1 = (int *)*(undefined4 *)(iVar4 + 0x1c);
      if (((*(int *)(iVar5 + 6) != ((int *)piVar1)[1]) || (*(int *)(iVar5 + 4) != *piVar1)) &&
         (uVar2 = *(undefined4 *)((int)*(undefined4 *)(iVar4 + 0x1c) + 4),
         uVar6 = (uint)*(byte *)((int)uVar2 + 0xc), uVar6 == 0)) {
        uVar6 = 10;
      }
    }
  }
  iVar4 = FUN_3bd6_2296(iVar4,uVar7,0x406,*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x14) + 6),
                        uVar9);
  if ((int)(uVar6 << 1) / iVar4 == 0) {
    iVar3 = iVar3 + 1;
  }
  if ((int)uVar6 / iVar4 == 2) {
    iVar3 = iVar3 + -1;
  }
  if (2 < (int)uVar6 / iVar4) {
    iVar3 = 1;
  }
  if (iVar3 < 1) {
    iVar3 = 1;
  }
  return iVar3;
}

