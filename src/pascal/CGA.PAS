unit Cga;
{ Super Kof CGA unit: CMONKEY segment 17e2, 11 routines (the CGA build's counterpart of unit Ega).

  Mode 4 (320x200x4, 2 bits per pixel, 80 bytes per row, even rows at B800:0000 and odd rows at
  B800:2000). The playfield is drawn into an 80-byte-wide off-screen buffer (UnitInit allocates it)
  and copied to the screen by ShowPlayfield; the HUD and pictures are drawn on the screen directly.
  Every routine's body is built-in assembler in the original (register juggling no TP 6 statement
  produces) inside an ordinary procedure, hence the stack check before each one.
  The blit routines take their source as two words (the callers pass Ofs(P^) and Seg(P^)).
  Sources: the asm (CMONKEY.EXE 17e2:0000-0466) and its call sites in CMONKEY's main program. }
{$S+}

interface

var
  { GLOBAL: CMONKEY 19cb:d532 cga_BlitColumn }
  BlitColumn: Word;                             { column in words (8 pixels); a tile is 2 wide }
  { GLOBAL: CMONKEY 19cb:d534 cga_BlitY }
  BlitY: Word;
  { GLOBAL: CMONKEY 19cb:d536 cga_BlitSrcOfs }
  BlitSrcOfs: Word;
  { GLOBAL: CMONKEY 19cb:d538 cga_BlitSrcSeg }
  BlitSrcSeg: Word;

procedure DrawTile;
procedure DrawTileLeftHalf;
procedure DrawTileRightHalf;
procedure ShowPlayfield;
procedure FillRect(X, Y: Integer; Width, Height, Color: Byte);
procedure PutSpriteMasked(X, Y: Integer; Width, Height: Byte; SrcOfs, SrcSeg: Word);
procedure PutImage(X, Y: Integer; Width, Height: Byte; SrcOfs, SrcSeg: Word);
procedure PutPicture(SrcOfs, SrcSeg: Word);
procedure InitMode04;
procedure SetPalette(Palette: Byte);

implementation

type
  PtrRec = record
    Ofs, Seg: Word;
  end;

var
  { GLOBAL: CMONKEY 19cb:d53a cga_Buffer }
  Buffer: Pointer;                              { the off-screen playfield, $3F40 bytes }
  { GLOBAL: CMONKEY 19cb:d53e cga_BufOfs }
  BufOfs: Word;
  { GLOBAL: CMONKEY 19cb:d540 cga_BufSeg }
  BufSeg: Word;

{ FUNCTION: CMONKEY 17e2:0000 cga_DrawTile }
procedure DrawTile;
{ Copy the 16x16 tile at BlitSrcSeg:BlitSrcOfs (4 bytes x 16 rows) into the buffer at (BlitColumn, BlitY). }
begin
  asm
        push ds
        mov al,byte ptr BlitY
        mov bl,80
        mul bl
        add ax,BlitColumn
        add ax,BlitColumn
        add ax,BufOfs
        mov di,ax
        mov si,BlitSrcOfs
        mov ax,BlitSrcSeg
        mov es,ax
        mov ax,BufSeg
        mov ds,ax
        mov ax,es:[si]; mov [di],ax; mov ax,es:[si+2]; mov [di+2],ax
        mov ax,es:[si+4]; mov [di+80],ax; mov ax,es:[si+6]; mov [di+82],ax
        mov ax,es:[si+8]; mov [di+160],ax; mov ax,es:[si+10]; mov [di+162],ax
        mov ax,es:[si+12]; mov [di+240],ax; mov ax,es:[si+14]; mov [di+242],ax
        mov ax,es:[si+16]; mov [di+320],ax; mov ax,es:[si+18]; mov [di+322],ax
        mov ax,es:[si+20]; mov [di+400],ax; mov ax,es:[si+22]; mov [di+402],ax
        mov ax,es:[si+24]; mov [di+480],ax; mov ax,es:[si+26]; mov [di+482],ax
        mov ax,es:[si+28]; mov [di+560],ax; mov ax,es:[si+30]; mov [di+562],ax
        mov ax,es:[si+32]; mov [di+640],ax; mov ax,es:[si+34]; mov [di+642],ax
        mov ax,es:[si+36]; mov [di+720],ax; mov ax,es:[si+38]; mov [di+722],ax
        mov ax,es:[si+40]; mov [di+800],ax; mov ax,es:[si+42]; mov [di+802],ax
        mov ax,es:[si+44]; mov [di+880],ax; mov ax,es:[si+46]; mov [di+882],ax
        mov ax,es:[si+48]; mov [di+960],ax; mov ax,es:[si+50]; mov [di+962],ax
        mov ax,es:[si+52]; mov [di+1040],ax; mov ax,es:[si+54]; mov [di+1042],ax
        mov ax,es:[si+56]; mov [di+1120],ax; mov ax,es:[si+58]; mov [di+1122],ax
        mov ax,es:[si+60]; mov [di+1200],ax; mov ax,es:[si+62]; mov [di+1202],ax
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:012b cga_DrawTileLeftHalf }
procedure DrawTileLeftHalf;
{ The left 8 pixels of the tile (the first word of each row) at (BlitColumn, BlitY). }
begin
  asm
        push ds
        mov al,byte ptr BlitY
        mov bl,80
        mul bl
        add ax,BlitColumn
        add ax,BlitColumn
        add ax,BufOfs
        mov di,ax
        mov si,BlitSrcOfs
        mov ax,BlitSrcSeg
        mov es,ax
        mov ax,BufSeg
        mov ds,ax
        mov ax,es:[si]; mov [di],ax
        mov ax,es:[si+4]; mov [di+80],ax
        mov ax,es:[si+8]; mov [di+160],ax
        mov ax,es:[si+12]; mov [di+240],ax
        mov ax,es:[si+16]; mov [di+320],ax
        mov ax,es:[si+20]; mov [di+400],ax
        mov ax,es:[si+24]; mov [di+480],ax
        mov ax,es:[si+28]; mov [di+560],ax
        mov ax,es:[si+32]; mov [di+640],ax
        mov ax,es:[si+36]; mov [di+720],ax
        mov ax,es:[si+40]; mov [di+800],ax
        mov ax,es:[si+44]; mov [di+880],ax
        mov ax,es:[si+48]; mov [di+960],ax
        mov ax,es:[si+52]; mov [di+1040],ax
        mov ax,es:[si+56]; mov [di+1120],ax
        mov ax,es:[si+60]; mov [di+1200],ax
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:01d8 cga_DrawTileRightHalf }
procedure DrawTileRightHalf;
{ The right 8 pixels of the tile (the second word of each row) at (BlitColumn, BlitY) + 8 pixels. }
begin
  asm
        push ds
        mov al,byte ptr BlitY
        mov bl,80
        mul bl
        add ax,BlitColumn
        add ax,BlitColumn
        add ax,BufOfs
        mov di,ax
        mov si,BlitSrcOfs
        mov ax,BlitSrcSeg
        mov es,ax
        mov ax,BufSeg
        mov ds,ax
        mov ax,es:[si+2]; mov [di+2],ax
        mov ax,es:[si+6]; mov [di+82],ax
        mov ax,es:[si+10]; mov [di+162],ax
        mov ax,es:[si+14]; mov [di+242],ax
        mov ax,es:[si+18]; mov [di+322],ax
        mov ax,es:[si+22]; mov [di+402],ax
        mov ax,es:[si+26]; mov [di+482],ax
        mov ax,es:[si+30]; mov [di+562],ax
        mov ax,es:[si+34]; mov [di+642],ax
        mov ax,es:[si+38]; mov [di+722],ax
        mov ax,es:[si+42]; mov [di+802],ax
        mov ax,es:[si+46]; mov [di+882],ax
        mov ax,es:[si+50]; mov [di+962],ax
        mov ax,es:[si+54]; mov [di+1042],ax
        mov ax,es:[si+58]; mov [di+1122],ax
        mov ax,es:[si+62]; mov [di+1202],ax
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:0287 cga_ShowPlayfield }
procedure ShowPlayfield;
{ Copy the playfield (48 bytes x 160 rows from buffer offset 504h, row 16, byte 4) to the screen. }
begin
  asm
        cld
        push ds
        push es
        mov si,BufOfs
        add si,504h
        mov ax,BufSeg
        mov ds,ax
        mov di,284h
        mov ax,0B800h
        mov es,ax
        mov bl,80
@Row:   mov cx,48
        rep movsb
        add di,1FD0h
        add si,32
        mov cx,48
        rep movsb
        sub di,1FE0h
        add si,32
        dec bl
        jnz @Row
        pop es
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:02cb cga_FillRect }
procedure FillRect(X, Y: Integer; Width, Height, Color: Byte);
{ Fill Width bytes x Height rows on the screen with the byte Color, from byte X of row Y (Y even). }
begin
  asm
        cld
        mov ax,0B800h
        mov es,ax
        mov ax,Y
        shr ax,1
        mov bl,80
        mul bl
        add ax,X
        mov di,ax
        mov dl,Width
        mov bl,dl
        mov dh,Height
        shr dh,1
        mov al,Color
        mov ch,0
        mov bh,0
@Row:   mov cl,dl
        rep stosb
        add di,2000h
        sub di,bx
        mov cl,dl
        rep stosb
        sub di,1FB0h
        sub di,bx
        dec dh
        jnz @Row
  end;
end;

{ FUNCTION: CMONKEY 17e2:0316 cga_PutSpriteMasked }
procedure PutSpriteMasked(X, Y: Integer; Width, Height: Byte; SrcOfs, SrcSeg: Word);
{ Draw a masked sprite into the buffer at word column X, row Y: Width words x Height rows of mask (AND)
  followed by the same size of image (OR). }
begin
  asm
        push ds
        mov ax,BufSeg
        mov es,ax
        mov ax,Y
        mov bl,80
        mul bl
        add ax,X
        add ax,X
        add ax,BufOfs
        mov di,ax
        mov si,SrcOfs
        xor ax,ax
        mov dl,Width
        shl dl,1
        mov dh,Height
        mov al,dl
        mul dh
        mov bx,ax
        mov ch,0
        mov ax,SrcSeg
        mov ds,ax
        mov cl,dh
        mov dh,0
@Row:   push cx
        mov cl,dl
@Byte:  mov al,es:[di]
        and al,[si]
        or al,[bx+si]
        mov es:[di],al
        inc si
        inc di
        loop @Byte
        add di,80
        sub di,dx
        pop cx
        loop @Row
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:0375 cga_PutImage }
procedure PutImage(X, Y: Integer; Width, Height: Byte; SrcOfs, SrcSeg: Word);
{ Copy Width words x Height rows to the screen at word column X, row Y (Y even). }
begin
  asm
        cld
        push ds
        mov ax,0B800h
        mov es,ax
        mov ax,Y
        shr ax,1
        mov bl,80
        mul bl
        add ax,X
        add ax,X
        mov di,ax
        mov si,SrcOfs
        xor ax,ax
        mov dl,Width
        shl dl,1
        mov dh,Height
        shr dh,1
        mov ch,0
        mov ax,SrcSeg
        mov ds,ax
        mov cl,dh
        mov dh,0
@Row:   push cx
        mov cl,dl
        rep movsb
        add di,2000h
        sub di,dx
        mov cl,dl
        rep movsb
        sub di,1FB0h
        sub di,dx
        pop cx
        loop @Row
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:03ce cga_PutPicture }
procedure PutPicture(SrcOfs, SrcSeg: Word);
{ Copy a playfield-sized picture (48 bytes x 160 rows) into the buffer's playfield. }
begin
  asm
        mov di,BufOfs
        add di,504h
        mov si,SrcOfs
        push ds
        mov ax,BufSeg
        mov es,ax
        mov ax,SrcSeg
        mov ds,ax
        cld
        mov dl,160
@Row:   mov cx,24
        rep movsw
        add di,32
        dec dl
        jnz @Row
        pop ds
  end;
end;

{ FUNCTION: CMONKEY 17e2:0402 cga_InitMode04 }
procedure InitMode04;
begin
  asm
        mov ax,4
        int 10h
  end;
end;

{ FUNCTION: CMONKEY 17e2:0413 cga_SetPalette }
procedure SetPalette(Palette: Byte);
{ Select CGA palette 0 or 1 (INT 10h AH=0Bh BH=1). }
begin
  asm
        mov ah,0Bh
        mov bh,1
        mov bl,Palette
        int 10h
  end;
end;

{ FUNCTION: CMONKEY 17e2:042a cga_UnitInit }
begin
  GetMem(Buffer, $3F40);
  FillChar(Buffer^, $3F40, 0);
  BufOfs := PtrRec(Buffer).Ofs;                { a plain word read: Ofs(Buffer^) would load it through les di }
  BufSeg := Seg(Buffer^);
end.
