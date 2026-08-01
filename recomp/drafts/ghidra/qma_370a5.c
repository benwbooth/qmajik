/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_0e55 at 4625:0e55
 * Census entries: 3E35:0E55
 */


/* WARNING: Instruction at (ram,0x0004f866) overlaps instruction at (ram,0x0004f864)
    */
/* WARNING: Removing unreachable block (ram,0x0004f93f) */

char * __cdecl16far
FUN_4625_0e55(uint *param_1,uint *param_2,char *param_3,int param_4,undefined2 param_5)

{
  byte bVar1;
  char cVar2;
  int *piVar3;
  undefined2 *puVar4;
  char *pcVar5;
  undefined1 uVar6;
  int iVar7;
  char *pcVar8;
  undefined2 uVar9;
  int iVar10;
  int iVar11;
  byte *pbVar12;
  undefined2 uVar13;
  long lVar14;
  char *pcVar15;
  undefined2 uVar16;
  undefined4 in_stack_0000ffe8;
  int iVar17;
  uint *puVar18;
  undefined4 uVar19;
  char *in_stack_0000fff4;
  
  if ((uint *)param_1 == DAT_6194_099d) {
    FUN_1000_1f02((uint *)param_1);
    FUN_1000_20d0();
    return (char *)0x0;
  }
  cVar2 = *(char *)CONCAT22(param_4,param_3);
  if ((((cVar2 != -6) && (cVar2 != -0xe)) && (cVar2 != -0xd)) &&
     ((cVar2 != -0xc && (cVar2 != -0xb)))) {
    if (cVar2 != -0x25) {
      FUN_4625_2371(param_1._2_2_,param_2,cVar2,0x4fe3);
      return (char *)0x0;
    }
    FUN_1000_16bc(param_1._2_2_,param_2,DAT_6194_0987,DAT_6194_0989,0);
    return (char *)0x0;
  }
  pcVar8 = (char *)s_it_is_banished__5f81_052d + 1 + DAT_5057_000a;
  if ((char *)0x3 < pcVar8) {
    FUN_1000_16bc(param_1._2_2_,param_2,DAT_6194_0983,DAT_6194_0985,0);
    return (char *)0x0;
  }
  pbVar12 = (byte *)((int)pcVar8 * 2);
  switch(pcVar8) {
  case (char *)0x0:
    bVar1 = *pbVar12;
    *pbVar12 = (byte)(CONCAT11((int)pcVar8 < 0,bVar1) >> 3) | bVar1 << 6;
    return pcVar8;
  case (char *)0x1:
    FUN_1000_11c6();
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x19c,0x6194,
                  (char)((uint *)param_1)[0x14]);
    FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    return (char *)0x0;
  case (char *)0x2:
    if (pbVar12 == (byte *)0x0 || ((int)pcVar8 < 0 != (int)pbVar12 < 0) != (int)pbVar12 < 0) {
      pcVar8 = (char *)s_broad_sword_50ae_43a2 + 5;
    }
    else {
      param_1 = (uint *)CONCAT22((int)param_1._2_2_ - (uint)((uint *)param_1 < (uint *)0x2250),
                                 (uint *)param_1 + -0x1128);
      *(uint *)CONCAT22(param_3,param_2) = *(uint *)CONCAT22(param_3,param_2) + 1;
    }
    uVar19 = 0x2238;
    puVar18 = param_1;
    iVar10 = FUN_1000_4114();
    *(uint *)CONCAT22(param_3,param_2) = *(uint *)CONCAT22(param_3,param_2) + iVar10;
    uVar13 = 0x1000;
    lVar14 = FUN_1000_411d(0x1000,(uint *)param_1,param_1._2_2_,0x2238,0,puVar18,uVar19,pcVar8);
    if (DAT_6341_0026 != 0) {
      uVar16 = 0;
      uVar13 = FUN_1000_411d(0x1000,lVar14,0x18,0);
      uVar9 = FUN_1000_4114(0x1000,lVar14,0x18,0,uVar13);
      uVar13 = 0x4f9c;
      iVar10 = FUN_4f9c_022f((char *)s_you_are_poisoned_5f0f_058c + 2 +
                             *(uint *)CONCAT22(param_3,param_2),0,uVar9,uVar16);
      if (iVar10 != 0) {
        lVar14 = lVar14 + 1;
      }
    }
    uVar6 = FUN_1000_411d(uVar13,lVar14,0x18,0);
    *(undefined1 *)(param_4 + 1) = uVar6;
    pcVar15 = (char *)FUN_1000_4114(0x1000,lVar14,0x18,0);
    pcVar8 = (char *)pcVar15;
    pcVar5 = pcVar15 + 1;
    param_1 = (uint *)(pcVar15 + 1);
    if ((*(uint *)CONCAT22(param_3,param_2) & 3) == 0) {
      if ((long)pcVar5 < 0x3d) {
        if (pcVar5 == (char *)0x3c) {
          *(undefined1 *)((int)param_2 + 3) = 2;
          *(undefined1 *)(param_2 + 1) = 0x1d;
          return pcVar8;
        }
      }
      else {
        param_1 = (uint *)CONCAT22((int)((ulong)pcVar5 >> 0x10) - (uint)(pcVar8 == (char *)0xffff),
                                   pcVar8);
      }
    }
    *(undefined1 *)((int)param_2 + 3) = 0;
    while( true ) {
      cVar2 = *(char *)(*(char *)((int)param_2 + 3) + 4);
      iVar10 = (int)cVar2 >> 0xf;
      if (((int)param_1._2_2_ <= iVar10) &&
         (((char *)iVar10 != param_1._2_2_ || ((uint *)param_1 <= (char *)(int)cVar2)))) break;
      pcVar8 = (char *)(int)*(char *)(*(char *)((int)param_2 + 3) + 4);
      param_1 = (uint *)CONCAT22(((int)param_1._2_2_ - ((int)pcVar8 >> 0xf)) -
                                 (uint)((uint *)param_1 < pcVar8),
                                 (char *)((int)(uint *)param_1 + -(int)pcVar8));
      *(char *)((int)param_2 + 3) = *(char *)((int)param_2 + 3) + '\x01';
    }
    *(char *)((int)param_2 + 3) = *(char *)((int)param_2 + 3) + '\x01';
    *(undefined1 *)(param_2 + 1) = param_1._0_1_;
    return (char *)CONCAT11(cVar2 >> 7,param_1._0_1_);
  }
  if ((*(int *)(pbVar12 + 2) != (int)((ulong)in_stack_0000ffe8 >> 0x10)) ||
     (*(int *)pbVar12 != (int)in_stack_0000ffe8)) {
    uVar19 = *(undefined4 *)((int)*(undefined4 *)((uint *)param_1 + 0xe) + 4);
    uVar13 = (undefined2)((ulong)uVar19 >> 0x10);
    iVar10 = (int)uVar19;
    in_stack_0000ffe8 = 0x40005ef8;
    in_stack_0000fff4 = param_1._2_2_;
    iVar10 = FUN_141d_3151(*(undefined2 *)(iVar10 + 0x14),*(undefined2 *)(iVar10 + 0x16),0x3eb);
    if (iVar10 != 0) {
      return (char *)0x0;
    }
  }
  piVar3 = *(int **)((uint *)param_1 + 0xe);
  iVar10 = ((int *)piVar3)[1];
  iVar17 = (int)((ulong)in_stack_0000ffe8 >> 0x10);
  iVar7 = (int)in_stack_0000ffe8;
  if ((iVar10 != iVar17) || (*piVar3 != iVar7)) {
    uVar13 = (undefined2)((ulong)*(undefined4 *)((uint *)param_1 + 0xe) >> 0x10);
    iVar11 = (int)*(undefined4 *)((uint *)param_1 + 0xe);
    iVar10 = *(int *)(iVar11 + 6);
    if ((iVar10 != iVar17) || (*(int *)(iVar11 + 4) != iVar7)) {
      in_stack_0000fff4 = (char *)0x1;
    }
  }
  if (param_2 == (uint *)0x0) {
    if (in_stack_0000fff4 == (char *)0x0) {
      piVar3 = *(int **)((uint *)param_1 + 0xe);
      if ((((int *)piVar3)[1] == iVar17) && (*piVar3 == iVar7)) {
        puVar4 = *(undefined2 **)((uint *)param_1 + 0xe);
        ((undefined2 *)puVar4)[1] = 0;
        *puVar4 = 0;
      }
      uVar13 = (undefined2)((ulong)*(undefined4 *)((uint *)param_1 + 0xe) >> 0x10);
      iVar10 = (int)*(undefined4 *)((uint *)param_1 + 0xe);
      if ((*(int *)(iVar10 + 6) == iVar17) && (*(int *)(iVar10 + 4) == iVar7)) {
        uVar13 = (undefined2)((ulong)*(undefined4 *)((uint *)param_1 + 0xe) >> 0x10);
        iVar10 = (int)*(undefined4 *)((uint *)param_1 + 0xe);
        *(undefined2 *)(iVar10 + 6) = 0;
        *(undefined2 *)(iVar10 + 4) = 0;
      }
    }
    else {
      FUN_227b_3327();
    }
  }
  else {
    FUN_227b_3d86();
    uVar13 = (undefined2)((ulong)in_stack_0000ffe8 >> 0x10);
    iVar17 = 0x5f63;
    uVar9 = 0x227b;
    iVar7 = FUN_141d_2648(*(undefined2 *)((int)in_stack_0000ffe8 + 0x14),
                          *(undefined2 *)((int)in_stack_0000ffe8 + 0x16),10);
    *(undefined2 *)(iVar7 + 0x12) = param_2;
    iVar7 = FUN_141d_2648(*(undefined2 *)(iVar17 + 0x14),*(undefined2 *)(iVar17 + 0x16),10);
    *(undefined2 *)(iVar7 + 0x12) = param_1._2_2_;
  }
  iVar10 = FUN_227b_3935();
  if (iVar10 != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b();
  }
  if ((DAT_5057_0145 == param_3) && (DAT_5057_0143 == param_2)) {
    FUN_1d01_05e5();
    FUN_4f4a_0043();
  }
  else if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (uint *)param_1)) {
    FUN_1d01_05e5();
    FUN_4f4a_0043();
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b();
}

