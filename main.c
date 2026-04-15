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

uint64_t 
  wk, bk,  // king
  wq, bq,  // queen
  wr, br,  // rook
  wb, bb,  // bishop
  wn, bn,  // horse
  wp, bp,  // pawn
  ms;      // already moved squares

uint64_t last_move[2];

#define same_line(p1, p2)    ( (p1) % 8 == (p2) % 8 )
#define same_column(p1, p2)  ( (p1) / 8 == (p2) / 8 )
#define coord_to_mask_bit(l, c) ( 1ULL << ( (l) * 8 + (c) - 9 ) )
#define add_lines(p1, n)     ( (n) > 0 ? (p1) << (8 * (n)) : (p1) >> (8 * (-n)) )
#define add_columns(p1, n)   ( (n) > 0 ? (p1) << (n) : (p1) >> (-n) )
#define is_blank(p1)         ( ! ( (p1) & ( white_pieces | black_pieces ) ) )
#define white_pieces         ( wk|wq|wr|wb|wn|wp )
#define black_pieces         ( bk|bq|br|bb|bn|bp )
#define all_pieces           ( white_pieces | black_pieces )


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
  wp = bp = wr = br = wn = bn = wb = bb = wq = bq = wk = bk = 0;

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
  if( add_lines(p1, aux1) == p2 &&
      is_blank( p2 )
  ) {
    if(white_pawn)
      wp = (wp | p2) ^ p1;
    else
      bp = (bp | p2) ^ p1;
    ms &= ~p1;
    last_move[0] = p1;
    last_move[1] = p2;
    return true;
  }

  // capture (TODO: implement en passant here)
  if( !is_blank // finish here 
      ( white_pawn ^ (white_pieces & p2 ) ) && 
      ( !same_column(p1, 0) && add_lines( add_columns(p1, -1), aux1 ) == p2 ) || 
      ( !same_column(p1, 7) && add_lines( add_columns(p1,  1), aux1 ) == p2 )
  ) {
    
  }

  // two square move
  if( add_lines(p1, aux2) == p2 &&
      is_blank( p2 ) &&
      is_blank( add_lines(p1, aux1) ) &&
      !(p1 & ms)
  ) {
    if(white_pawn)
      wp = (wp | p2) ^ p1;
    else
      bp = (bp | p2) ^ p1;
    ms |= p1;
    last_move[0] = p1;
    last_move[1] = p2;
    return true;
  }

  return false;
}

int main(int argc, char** argv) {
  initialize_board();
  show_table(true);
  move_pawn(coord_to_mask_bit(2, 2), coord_to_mask_bit(4,2));
  move_pawn(coord_to_mask_bit(4, 2), coord_to_mask_bit(5,2));
  move_pawn(coord_to_mask_bit(7, 5), coord_to_mask_bit(5,5));
  move_pawn(coord_to_mask_bit(7, 3), coord_to_mask_bit(6,3));
  show_table(true);
  return 0;
}
