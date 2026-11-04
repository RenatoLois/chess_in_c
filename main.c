/*
*           .-'-.
*           \   /
*         .-'''''-.
*       \/\_/\_/\_/\/
*        \         /
*         \       /
*         /       \
*       __|-------|__
*      /_____________\
*          |     |
*          \     /
*          |     |
*          |     |
*          /     \
*          |     |
*         /       \
*        /         \
*        \         /
*      .-'         '-.
*      \             /
*  ..--''           ''--..
*   \___________________/
*
*/

#include <stdio.h>
#include <stdint.h>

// if you want to remove stdint header, you can uncomment this on some systems:
// #define uint64_t unsigned long long

// p1 and p2 are "position 1" and position "2"

#define bool int
#define true 1
#define false 0

uint16_t  // piece types
// theses values are very important, dont change then.
  wkt = 0xC0FE, bkt = 0x1DEA,  // king
  wqt = 0xAC1D, bqt = 0xDA7E,  // queen
  wrt = 0x5EED, brt = 0xDEAD,  // rook
  wbt = 0x5AFE, bbt = 0xFADE,  // bishop
  wnt = 0xBABE, bnt = 0xC0DE,  // horse
  wpt = 0xFACE, bpt = 0xD05E,  // pawn
  nnt = 0x0000;                // none

uint64_t 
  wk, bk,  // king
  wq, bq,  // queen
  wr, br,  // rook
  wb, bb,  // bishop
  wn, bn,  // horse
  wp, bp,  // pawn
  ms;      // already moved squares

uint64_t last_move[2];
uint16_t last_piece_moved;
uint16_t last_piece_captured;
bool last_piece_origin_first_move;

#define same_row(p1, p2)         ( (p1) / 8 == (p2) / 8 )
#define same_column(p1, p2)      ( (p1) % 8 == (p2) % 8 )
#define coord_to_mask_bit(l, c)  ( 1ULL << ( (l) * 8 + (c) - 9 ) )
#define add_rows(p, n)           ( (n) > 0 ? (p) << (8 * (n)) : (p) >> (8 * (-n)) )
#define add_columns(p, n)        ( (n) > 0 ? (p) << (n) : (p) >> (-n) )
#define is_blank(p)              ( ! ( (p) & ( white_pieces | black_pieces ) ) )
#define white_pieces             ( wk|wq|wr|wb|wn|wp )
#define black_pieces             ( bk|bq|br|bb|bn|bp )
#define all_pieces               ( white_pieces | black_pieces )
#define col_1                    0
#define col_8                    7
#define row_1                    0
#define row_8                    1ULL << ( 8 * 7 )
#define bitmask_to_coord(p)
#define clean_square(p) do { \
    wk &= ~(p); \
    wq &= ~(p); \
    wr &= ~(p); \
    wb &= ~(p); \
    wn &= ~(p); \
    wp &= ~(p); \
    bk &= ~(p); \
    bq &= ~(p); \
    br &= ~(p); \
    bb &= ~(p); \
    bn &= ~(p); \
    bp &= ~(p); \
} while(0)

void show_table(bool orientation_white_on_bottom) { // true -> white on the bottom, false -> black on the bottom
  // logic to iterate from 0 to 63 or from 63 to 0.
  uint64_t position_bit_mask;
  int negative_factor, base_for_sum, shift_value;
  negative_factor = orientation_white_on_bottom ? 1 : -1;
  base_for_sum = orientation_white_on_bottom ? 0 : 63;

  const uint64_t pieces[] = {
    wk, bk,
    wq, bq, 
    wr, br, 
    wb, bb, 
    wn, bn, 
    wp, bp
  };

  const static char symbols[] = {
    'K', 'k',
    'Q', 'q',
    'R', 'r',
    'B', 'b',
    'N', 'n',
    'P', 'p'
  };

  int i;
  printf("   ");
  for(int i_0 = 0; i_0 < 8; i_0++) {
    printf("---------------------------------\n %c ", orientation_white_on_bottom ? 'H' - i_0 : 'A' + i_0);
    for(int i_1 = 0; i_1 < 8; i_1++) {
      i = (7 - i_0) * 8 + i_1;
      shift_value = base_for_sum + (i * negative_factor);
      position_bit_mask = 1ULL << shift_value;
      for(int j = 0; j < 12; j++) {
        if( position_bit_mask & pieces[j] ) {
          printf("| %c ", symbols[j]);
          break;
        }
        if(j == 11) {
          printf("|   ");
        }
      }
    }
    printf("|\n   ");
  }
  printf("---------------------------------\n");
  printf(orientation_white_on_bottom ?
    "     1   2   3   4   5   6   7   8\n" :
    "     8   7   6   5   4   3   2   1\n"
  );
}

void initialize_board() {
  wp = bp = wr = br = wn = bn = wb = bb = wq = bq = wk = bk = ms = 0;

  wp |= 0b11111111ULL << 8 * 1;
  bp |= 0b11111111ULL << 8 * 6;

  wr |= 0b10000001ULL << 8 * 0;
  br |= 0b10000001ULL << 8 * 7;

  wn |= 0b01000010ULL << 8 * 0;
  bn |= 0b01000010ULL << 8 * 7;

  wb |= 0b00100100ULL << 8 * 0;
  bb |= 0b00100100ULL << 8 * 7;

  wq |= 0b00010000ULL << 8 * 0;
  bq |= 0b00010000ULL << 8 * 7;

  wk |= 0b00001000ULL << 8 * 0;
  bk |= 0b00001000ULL << 8 * 7;
}

bool move_pawn(uint64_t p1, uint64_t p2) {
  // assuming that this is definitely a pawn, not a blank square or another piece
  bool white_pawn = p1 & wp;

  int aux1, aux2;
  aux1 = white_pawn ? 1 : -1;
  aux2 = white_pawn ? 2 : -2;

  // normal move
  if( (
        !( white_pawn ? same_row(p1, row_8) : same_row(p1, row_1) ) &&
        add_rows(p1, aux1) == p2
      ) &&
      is_blank( p2 )
  ) {
    if(white_pawn)
      wp = (wp | p2) ^ p1;
    else
      bp = (bp | p2) ^ p1;
    
    if (ms & p1) {
      last_piece_origin_first_move = false;
    } else {
      last_piece_origin_first_move = true;
    }

    ms |= p1;
    last_move[0] = p1;
    last_move[1] = p2;
    last_piece_moved = white_pawn ? wpt : bpt;
    return true;
  }

  // two square move
  if( !( white_pawn ? same_row(p1, row_8) : same_row(p1, row_1) ) &&
      !( white_pawn ? same_row(p1, add_rows(row_8, -1)) : same_row(p1, add_rows(row_1, 1)) ) &&
      add_rows(p1, aux2) == p2 &&
      is_blank( p2 ) &&
      is_blank( add_rows(p1, aux1) ) &&
      !(p1 & ms)
  ) {
    if(white_pawn)
      wp = (wp | p2) ^ p1;
    else
      bp = (bp | p2) ^ p1;
    
    if (ms & p1) {
      last_piece_origin_first_move = false;
    } else {
      last_piece_origin_first_move = true;
    }

    ms |= p1;
    last_move[0] = p1;
    last_move[1] = p2;
    last_piece_moved = white_pawn ? wpt : bpt;

    return true;
  }

  // capture
  if
  ( (
      ( !(same_column(p1, col_8))  &&  (same_column(add_columns(p1,  1), p2)) ) ||
      ( !(same_column(p1, col_1))  &&  (same_column(add_columns(p1, -1), p2)) )
    ) && (
      (
        same_row(add_rows(p1, aux1), p2) &&
        ( white_pawn ? (p2 & black_pieces) : (p2 & white_pieces) )
      ) ||
      (
        is_blank(p2) &&
        !( same_row(p2, white_pawn ? row_1 : row_8) ) &&
        !( same_row(p2, white_pawn ? add_rows(row_1, 1) : add_rows(row_8, -1) ) ) &&
        last_move[0] == add_rows(p2, -aux2) && 
        last_move[1] == p2
      )
    )
  ) {
    if(!is_blank(p2)) {
      clean_square(p2);
      if(white_pawn) {
        wp = (wp | p2) ^ p1;
      } else {
        bp = (bp | p2) ^ p1;
      }
    } else {
      clean_square(add_rows(p2, -aux1));
      if(white_pawn) {
        wp = (wp | p2) ^ p1;
      } else {
        bp = (bp | p2) ^ p1;
      }
    }

    if (ms & p1) {
      last_piece_origin_first_move = false;
    } else {
      last_piece_origin_first_move = true;
    }

    ms |= p1;
    last_move[0] = p1;
    last_move[1] = p2;
    last_piece_moved = white_pawn ? wpt : bpt;

    return true;

  }

  return false;
}


bool move_knight(uint64_t p1, uint64_t p2) {

}


int main(int argc, char** argv) {
  initialize_board();
  int p1c, p1l, p2c, p2l;
  while (true) {
    show_table(true);
    printf("enter p1: ");
    scanf("%d%d", &p1l, &p1c);
    printf("enter p2: ");
    scanf("%d%d", &p2l, &p2c);
    move_pawn(coord_to_mask_bit(p1l, p1c), coord_to_mask_bit(p2l, p2c));
  }

  return 0;
}
