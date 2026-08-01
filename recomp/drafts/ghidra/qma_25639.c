/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0179 at 354c:0179
 * Census entries: 2D5C:0179
 */


undefined2 __cdecl16far FUN_354c_0179(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int in_DX;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  iVar2 = *(int *)((int)param_2 + 0x12);
  do {
    uVar5 = (undefined2)((ulong)param_1 >> 0x10);
    iVar4 = (int)param_1;
    iVar1 = FUN_141d_2648(*(undefined2 *)(iVar4 + 0x14),*(undefined2 *)(iVar4 + 0x16),0x80,uVar6);
    do {
      if ((iVar1 == 0 && in_DX == 0) || (iVar2 < 1)) {
        if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
          if (iVar1 == 0 && in_DX == 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0xe,0x5f81);
          }
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x1f,0x5f81);
        }
        return 0;
      }
      iVar2 = iVar2 - *(int *)(iVar1 + 0x12);
    } while (iVar2 < 0);
    iVar3 = iVar2;
    FUN_141d_2ce5(iVar4,uVar5,iVar1,in_DX);
    in_DX = iVar3;
  } while( true );
}

