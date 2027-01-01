  .syntax unified
  .arch armv8-a
  .arm
  movw r1, #0
  movt r1, #0x0900
  mov r0, #0x5a
  str r0, [r1]
  ldr r2, [r1, #4]
  str r2, [r1]
  mrc p15, 0, r3, c0, c1, 0
  str r3, [r1]
  cmp r0, #0
  mrceq p15, 0, r3, c0, c2, 0
  mrcne p15, 0, r3, c0, c2, 0
  str r3, [r1]
  mrcne p15, 0, r4, c12, c12, 3
  str r4, [r1]
  mrc p15, 0, r4, c1, c0, 1
  ldrne r2, [r1, #4]
  add r5, pc, #1
  bx r5
  .thumb
  cmp r0, #0
  ittee ne
  ldrne r2, [r1, #4]
  strne r2, [r1]
  ldreq r2, [r1, #4]
  streq r2, [r1]
  str r2, [r1]
  movw r0, #9
  movt r0, #0x8400
  hvc #0
  b .
