/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2dea at 141d:2dea
 * Census entries: 0C2D:2DEA
 */


undefined2 __cdecl16far FUN_141d_2dea(undefined4 param_1,undefined4 *param_2)

{
  undefined2 *puVar1;
  bool bVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  if (((int)param_1 == 0 && param_1._2_2_ == 0) || (*(int *)((int)param_1 + 0x10) == 0x80)) {
LAB_141d_2e20:
    uVar5 = 1;
  }
  else {
    puVar3 = (undefined4 *)param_2;
    iVar4 = param_2._2_2_;
    if ((undefined4 *)param_2 != (undefined4 *)0x0 || param_2._2_2_ != 0) {
      if (*(int *)((undefined4 *)param_2 + 3) == 0x80) goto LAB_141d_2e20;
      bVar2 = false;
      while( true ) {
        if ((undefined4 *)param_2 == (undefined4 *)0x0 && param_2._2_2_ == 0) break;
        if ((*(uint *)((undefined4 *)param_2 + 3) & 1) == 0) {
          bVar2 = true;
        }
        if (*(int *)((int)(undefined4 *)param_2 + 0xe) == 0x3ee) {
          puVar1 = (undefined2 *)(*(int *)((int)(undefined4 *)param_2 + 10) * 4 + 0x16d1);
          (*(code *)*puVar1)(0x141d,(int)param_1,param_1._2_2_,(undefined4 *)param_2,param_2._2_2_,
                             uVar5);
        }
        if (bVar2) break;
        param_2 = (undefined4 *)*param_2;
      }
      FUN_141d_2ce5((int)param_1,param_1._2_2_,puVar3,iVar4);
    }
    uVar5 = 0;
  }
  return uVar5;
}

