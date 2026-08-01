/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_0aeb at 2bbc:0aeb
 * Census entries: 1758:D22B
 */


undefined2 __cdecl16far FUN_2bbc_0aeb(undefined4 param_1)

{
  undefined2 *puVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int local_6;
  int iStack_4;
  
  uVar7 = 0x4fe3;
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    local_6 = (int)*(undefined4 *)*(undefined4 *)((int)param_1 + 0x1c);
    iStack_4 = (int)((ulong)*(undefined4 *)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
    if (local_6 != 0 || iStack_4 != 0) {
      iVar3 = FUN_141d_3223(local_6,iStack_4,0x3eb,0x4fe3);
      if (iVar3 == 0) {
        puVar1 = (undefined2 *)*(undefined4 *)((int)param_1 + 0x1c);
        ((undefined2 *)puVar1)[1] = 0;
        *puVar1 = 0;
        uVar5 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
        iVar3 = (int)*(undefined4 *)((int)param_1 + 0x1c);
        if ((*(int *)(iVar3 + 6) == iStack_4) && (*(int *)(iVar3 + 4) == local_6)) {
          uVar5 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
          iVar3 = (int)*(undefined4 *)((int)param_1 + 0x1c);
          *(undefined2 *)(iVar3 + 6) = 0;
          *(undefined2 *)(iVar3 + 4) = 0;
        }
      }
      else {
        local_6 = 0;
        iStack_4 = 0;
      }
    }
    if (local_6 == 0 && iStack_4 == 0) {
      uVar2 = *(undefined4 *)((int)*(undefined4 *)((int)param_1 + 0x1c) + 4);
      local_6 = (int)uVar2;
      iStack_4 = (int)((ulong)uVar2 >> 0x10);
      iVar3 = FUN_141d_3223(local_6,iStack_4,0x3eb,uVar7);
      if (iVar3 != 0) {
        return 0;
      }
      uVar5 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
      iVar3 = (int)*(undefined4 *)((int)param_1 + 0x1c);
      uVar6 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
      iVar4 = (int)*(undefined4 *)((int)param_1 + 0x1c);
      if ((*(int *)(iVar3 + 6) == *(int *)(iVar4 + 10)) &&
         (*(int *)(iVar3 + 4) == *(int *)(iVar4 + 8))) {
        iVar3 = FUN_141d_3223(local_6,iStack_4,0x3ea,uVar7);
        if (iVar3 != 0) {
          return 0;
        }
        uVar5 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
        iVar3 = (int)*(undefined4 *)((int)param_1 + 0x1c);
        *(undefined2 *)(iVar3 + 10) = 0;
        *(undefined2 *)(iVar3 + 8) = 0;
      }
      uVar5 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
      iVar3 = (int)*(undefined4 *)((int)param_1 + 0x1c);
      *(undefined2 *)(iVar3 + 6) = 0;
      *(undefined2 *)(iVar3 + 4) = 0;
    }
    if (local_6 != 0 || iStack_4 != 0) {
      *(undefined1 *)(local_6 + 0xd) = *(undefined1 *)((int)param_1 + 0x2b);
      *(undefined1 *)(local_6 + 0xe) = *(undefined1 *)((int)param_1 + 0x2c);
      FUN_141d_3223(local_6,iStack_4,0x3ee,uVar7);
      FUN_1af5_032c(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                    local_6,iStack_4);
    }
  }
  return 0;
}

