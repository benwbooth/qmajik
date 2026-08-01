/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_3223 at 141d:3223
 * Census entries: 0C2D:3223
 */


undefined2 __cdecl16far FUN_141d_3223(undefined4 *param_1,undefined2 param_2)

{
  undefined4 uVar1;
  bool bVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  if ((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) {
    uVar3 = 0;
  }
  else {
    uVar3 = 0;
    uVar1 = *(undefined4 *)((uint)*(byte *)((int)(undefined4 *)param_1 + 0x13) * 4 + 0x4187);
    uVar1 = *(undefined4 *)
             ((int)uVar1 + (uint)*(byte *)((int)(undefined4 *)param_1 + 0x12) * 0xb + 5);
    bVar2 = false;
    if ((*(uint *)((int)uVar1 + (uint)*(byte *)((int)(undefined4 *)param_1 + 0xf) * 0x21 + 0x1f) &
        0x8000) != 0) {
      bVar2 = true;
    }
    while( true ) {
      if (((((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) ||
           (uVar3 = FUN_141d_3151(*(undefined2 *)((undefined4 *)param_1 + 5),
                                  *(undefined2 *)((int)(undefined4 *)param_1 + 0x16),param_2,
                                  (undefined4 *)param_1,param_1._2_2_,uVar4),
           *(int *)((undefined4 *)param_1 + 4) == 0x80)) || (bVar2)) ||
         ((*(uint *)((undefined4 *)param_1 + 4) & 1) == 0)) break;
      param_1 = (undefined4 *)*param_1;
    }
  }
  return uVar3;
}

