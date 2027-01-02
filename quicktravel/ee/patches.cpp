// The parts of Quick Travel+ 6.1 that were pnach files: scrolling menus, Square everywhere.
// Assembly moved here from code caves; the edits to the game itself are at the end.
#include <irxme_ee.hpp>

IRXME_CODE(R"(
msg_open:
	sh $18,26($17)
	lui   $4, %hi(msg_line_count)
	sh $18, %lo(msg_line_count)($4)
	sw $0, %lo(msg_top_line)($4)
	sw $0, %lo(msg_cursor)($4)
	sw $0, %lo(msg_started)($4)
	j 0x3a3a0c
	nop

msg_input:
	lui   $2, %hi(msg_line_count)
	lw $4, %lo(msg_line_count)($2)
	lw $5, %lo(msg_rows)($2)
	addiu $6, $2, %lo(msg_top_line)
	addiu $7, $2, %lo(msg_cursor)
	jal 0x11abd0
	nop
	or $4,$21,$0
	jal 0x3a7a40
	nop
	j 0x3a7778
	nop

msg_width_once:
	lui   $2, %hi(msg_line_count)
	lw $3, %lo(msg_started)($2)
	bne $3,$0,L9d2cb0
	nop
	addiu $3,$0,1
	sw $3, %lo(msg_started)($2)
	lh $5,88($4)
	sw $5, %lo(msg_cursor)($2)
L9d2cb0:
	lw $5, %lo(msg_cursor)($2)
	lw $5, %lo(msg_cursor)($2)
	j 0x3a8188
	addiu $3,$0,-1

msg_clamp_lines:
	addiu $2,$0,4
	slt $2,$2,$3
	beq $2,$0,L9d2cf4
	nop
	addiu $3,$0,4
	lui   $7, %hi(msg_rows)           # more rows: the first one is higher up
	lw $7, %lo(msg_rows)($7)
	subu $7,$7,$3
	subu $5,$5,$7
L9d2cf4:
	addiu $2,$0,4
	j 0x3a81a4
	nop

msg_skip_to_top:
	addiu $29,$29,-32
	sd $25,0($29)
	sd $30,16($29)
	addiu $25,$0,15
	bne $25,$21,L9d2d6c
	nop
	lui   $25, %hi(msg_line_count)
	lw $25, %lo(msg_top_line)($25)
	addiu $30,$0,0
	beq $0,$0,L9d2d64
	nop
L9d2d5c:
	lw $20,40($20)
	addiu $30,$30,1
L9d2d64:
	bne $30,$25,L9d2d5c
	nop
L9d2d6c:
	lui   $25, %hi(msg_rows)
	lw $25, %lo(msg_rows)($25)
	addiu $25,$25,1
	j 0x3b16a0
	nop

msg_next_line:
	addiu $3,$0,15
	bne $3,$21,L9d2e40
	nop
	addiu $3,$0,1
	sub $25,$25,$3
	beq $25,$0,L9d2e24
	nop
	bne $20,$0,L9d2e38
	nop
L9d2e24:
	ld $25,0($29)
	ld $30,16($29)
	addiu $29,$29,32
	j 0x3b16a8
	nop
L9d2e38:
	j 0x3b149c
	nop
L9d2e40:
	bne $20,$0,L9d2e38
	nop
	beq $0,$0,L9d2e24
	nop

msg_line_y:
	addiu $2,$0,15
	bne $21,$2,L9d2f34
	nop
	addiu $2,$0,4
	lui   $3, %hi(msg_line_count)
	lw $3, %lo(msg_line_count)($3)
	slt $2,$2,$3
	beq $2,$0,L9d2f34
	nop
	sll $2,$25,3                      # y = 2728 - 200 * rows that are left, with this one
	sll $3,$25,6
	addu $2,$2,$3
	sll $3,$3,1
	addu $2,$2,$3
	addiu $22,$0,2728
	subu $22,$22,$2
	beq $0,$0,L9d2f38
	nop
L9d2f34:
	lw $22,8($20)
L9d2f38:
	j 0x3b14a8
	nop

menu_wrap:
	lui   $8, %hi(msg_rows)
	lw $8, %lo(msg_rows)($8)
	bne $20,$8,L9d2f84
	nop
	j 0x11b070
	nop
L9d2f84:
	beq $3,$0,L9d2f94
	nop
	j 0x11af64
	nop
L9d2f94:
	j 0x11afe4
	nop

msg_draw_scrollbar:
	jal 0x115980
	nop
	lui   $3, %hi(msg_line_count)
	lw $4, %lo(msg_rows)($3)
	lw $3, %lo(msg_line_count)($3)
	slt $3,$4,$3
	beq $3,$0,L9d3584
	nop
	daddu $4,$0,$0
	lw $5,-18076($28)
	addiu $6,$0,44
	jal 0x1158b0
	nop
	daddu $17,$2,$0
	addiu $4,$0,213
	mtc1 $4,$f0
	nop
	cvt.s.w $f0,$f0
	swc1 $f0,16($2)
	addiu $4,$0,250
	mtc1 $4,$f0
	nop
	cvt.s.w $f0,$f0
	swc1 $f0,20($2)
	sw $0,44($2)
	sb $16,25($2)
	daddu $4,$17,$0
	addiu $5,$0,1
	jal 0x1127d0
	nop
	daddu $4,$17,$0
	jal 0x115980
	nop
	daddu $4,$0,$0
	lw $5,-18076($28)
	addiu $6,$0,45
	jal 0x1158b0
	nop
	daddu $17,$2,$0
	addiu $4,$0,213
	mtc1 $4,$f0
	nop
	cvt.s.w $f0,$f0
	swc1 $f0,16($2)
	addiu $4,$0,320
	mtc1 $4,$f0
	nop
	cvt.s.w $f0,$f0
	swc1 $f0,20($2)
	sw $0,44($2)
	sb $16,25($2)
	daddu $4,$17,$0
	addiu $5,$0,1
	jal 0x1127d0
	nop
	daddu $4,$17,$0
	jal 0x115980
	nop
	daddu $4,$0,$0
	lw $5,-18076($28)
	addiu $6,$0,43
	jal 0x1158b0
	nop
	daddu $17,$2,$0
	addiu $4,$0,215
	lui $4,0x4356
	ori $1,$0,0xeb85
	addu $4,$4,$1
	mtc1 $4,$f0
	nop
	swc1 $f0,16($2)
	addiu $4,$0,245
	mtc1 $4,$f2
	nop
	cvt.s.w $f2,$f2
	lui   $6, %hi(msg_line_count)
	lw $5, %lo(msg_line_count)($6)
	addiu $4,$5,-4
	blez $4,L9d3528
	nop
	lw $3, %lo(msg_top_line)($6)
	addiu $6,$0,53
	mult $3,$6
	mflo $6
	div $0,$6,$4
	nop
	nop
	mflo $6
	beq $0,$0,L9d352c
	nop
L9d3528:
	daddu $6,$0,$0
L9d352c:
	mtc1 $6,$f0
	nop
	cvt.s.w $f1,$f0
	lui $6,0x4208
	mtc1 $6,$f0
	nop
	add.s $f0,$f0,$f2
	add.s $f1,$f0,$f1
	lui $6,0x41c0
	mtc1 $6,$f0
	nop
	sub.s $f2,$f1,$f0
	swc1 $f2,20($2)
	sw $0,44($2)
	sb $16,25($2)
	daddu $4,$17,$0
	addiu $5,$0,1
	jal 0x1127d0
	nop
	daddu $4,$17,$0
	jal 0x115980
	nop
L9d3584:
	j 0x3ab274
	nop

	.data
	.balign 32                     # one %hi serves all five
msg_line_count:	.word 0
msg_top_line:	.word 0
msg_cursor:	.word 0
msg_started:	.word 0
	.globl msg_rows
msg_rows:	.word 4                # options one can see at once, see select_rows() in menu.cpp
	.text
)");

IRXME_PATCH(0011af5c, " j menu_wrap\n nop");
IRXME_PATCH(001c8998, " nop");    // Square works everywhere
IRXME_PATCH(003a3a04, " j msg_open\n sw $2,12($17)");
IRXME_PATCH(003a7770, " j msg_input\n nop");
IRXME_PATCH(003a7d48, " nop");
IRXME_PATCH(003a7fd0, " addiu $5,$0,15");
IRXME_PATCH(003a8180, " j msg_width_once\n nop");
IRXME_PATCH(003a819c, " j msg_clamp_lines\n lh $3,26($6)");
IRXME_PATCH(003ab26c, " j msg_draw_scrollbar\n nop");
IRXME_PATCH(003b1494, " j msg_skip_to_top\n nop");
IRXME_PATCH(003b14a0, " j msg_line_y");
IRXME_PATCH(003b16a0, " j msg_next_line\n nop");

// Two functions for scripts, by Tupelov: where are we? The menu doesn't need them, FlowScript mods do.
IRXME_FUNCTION(void, script_return_int, 0x0035F060, int);
static u32 get_field_major() { script_return_int(IRXME_VARIABLE(int, 0x0095AFC0)); return 1; }
static u32 get_field_minor() { script_return_int(IRXME_VARIABLE(int, 0x0095AFC4)); return 1; }
IRXME_REPLACE(007b93c0, u32 (*)(), get_field_major);     // 0x22
IRXME_REPLACE(007b93c8, u32 (*)(), get_field_minor);     // 0x23
IRXME_REPLACE(007b93cc, u32, 0);
