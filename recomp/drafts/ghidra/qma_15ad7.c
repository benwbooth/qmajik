/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_3327 at 227b:3327
 * Census entries: 1A8B:3327
 */


undefined2 __cdecl16far FUN_227b_3327(undefined4 param_1,int *param_2)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  int *piVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined4 local_e;
  
  if ((int *)param_2 != (int *)0x0 || param_2._2_2_ != 0) {
    uVar6 = (undefined2)((ulong)param_1 >> 0x10);
    iVar3 = (int)param_1;
    piVar1 = (int *)*(undefined4 *)(iVar3 + 0x18);
    while( true ) {
      local_e._0_2_ = (int *)piVar1;
      local_e._2_2_ = (int)((ulong)piVar1 >> 0x10);
      if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
         ((local_e._2_2_ == param_2._2_2_ && ((int *)local_e == (int *)param_2)))) break;
      piVar1 = *(int **)piVar1;
    }
    if ((int *)local_e != (int *)0x0 || local_e._2_2_ != 0) {
      *(undefined1 *)((int)(int *)local_e + 0xd) = *(undefined1 *)(iVar3 + 0x2b);
      *(undefined1 *)((int *)local_e + 7) = *(undefined1 *)(iVar3 + 0x2c);
      FUN_141d_3223((int *)param_2,param_2._2_2_,0x3f0,0x4fe3);
      uVar2 = *(undefined4 *)((uint)*(byte *)((int)(int *)param_2 + 0x13) * 4 + 0x4187);
      uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)((int *)param_2 + 9) * 0xb + 5);
      local_e = piVar1;
      if ((*(uint *)((int)uVar2 + (uint)*(byte *)((int)(int *)param_2 + 0xf) * 0x21 + 0x1f) & 0x8000
          ) == 0) {
        while ((((int *)local_e)[8] & 1U) != 0) {
          local_e = *(int **)local_e;
          uVar7 = (undefined2)((ulong)local_e >> 0x10);
          *(undefined1 *)((int)(int *)local_e + 0xd) = *(undefined1 *)(iVar3 + 0x2b);
          *(undefined1 *)((int *)local_e + 7) = *(undefined1 *)(iVar3 + 0x2c);
        }
      }
      else {
        while ((*local_e != 0 || ((int *)local_e)[1] != 0 &&
               ((*(uint *)((int)*(undefined4 *)local_e + 0x10) & 0x10) != 0))) {
          do {
            local_e = *(int **)local_e;
            piVar4 = (int *)local_e;
            uVar7 = (undefined2)((ulong)local_e >> 0x10);
            *(undefined1 *)((int)piVar4 + 0xd) = *(undefined1 *)(iVar3 + 0x2b);
            *(undefined1 *)(piVar4 + 7) = *(undefined1 *)(iVar3 + 0x2c);
          } while ((piVar4[8] & 1U) != 0);
        }
      }
      piVar4 = (int *)local_e;
      uVar7 = (undefined2)((ulong)local_e >> 0x10);
      if ((*(int *)(iVar3 + 0x1a) == param_2._2_2_) &&
         ((int *)*(undefined2 *)(iVar3 + 0x18) == (int *)param_2)) {
        iVar5 = *local_e;
        *(int *)(iVar3 + 0x1a) = piVar4[1];
        *(int *)(iVar3 + 0x18) = iVar5;
      }
      if (((int *)param_2)[2] != 0 || ((int *)param_2)[3] != 0) {
        iVar3 = *local_e;
        piVar1 = *(int **)((int *)param_2 + 2);
        ((int *)piVar1)[1] = piVar4[1];
        *piVar1 = iVar3;
      }
      if (*local_e != 0 || piVar4[1] != 0) {
        iVar3 = ((int *)param_2)[2];
        uVar6 = (undefined2)((ulong)*(undefined4 *)local_e >> 0x10);
        iVar5 = (int)*(undefined4 *)local_e;
        *(int *)(iVar5 + 6) = ((int *)param_2)[3];
        *(int *)(iVar5 + 4) = iVar3;
      }
      piVar4[1] = 0;
      *local_e = 0;
      ((int *)param_2)[3] = 0;
      ((int *)param_2)[2] = 0;
      return 0;
    }
  }
  return 1;
}

