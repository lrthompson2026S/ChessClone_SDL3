#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_render.h>
#include <algorithm>
#include <bitset>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "Board.hpp"
#include "FenError.hpp"
#include "Magic/BishopMoves.hpp"
#include "Magic/RookMoves.hpp"
#include "SDL3Error.hpp"
#include "Types.hpp"

namespace chessSDL3
{
	using namespace types;
	using namespace precomputed::RookMoves;
	using namespace precomputed::BishopMoves;

	constexpr size_t BOARD_UNSCALED_SIDE_LENGTH = 3360;
	constexpr size_t BOARD_UNSCALED_BORDER_OFFSET = 80;
	constexpr size_t BOARD_UNSCALED_PIECE_SIZE = 400;

	// Helper function definitions remain unchanged for now
	constexpr Square::Square Board::RFtoSquare( int rank, int file )
	{
		// Note: Takes 0-indexed rank (0-7) and file (0-7)
		if ( rank < 0 || rank >= 8 || file < 0 || file >= 8 ) return Square::None;
		unsigned int bitPosition = ( rank * 8 ) + file;
		return static_cast< Square::Square >( 1ULL << bitPosition );
	}

	constexpr int Board::SquareToIndex( Square::Square square )
	{
		if ( square == Square::None ) return -1;
		for ( int i = 0; i < 64; i++ )
		{
			if ( square >> i & 1 ) return i;
		}
		return -1;
	}

	constexpr Square::Square Board::IndexToSquare( int index )
	{
		return static_cast< Square::Square >( 1ULL << index );
	}

	void Board::SetBit( bitboard &board, Square::Square square, bool on )
	{
		if ( on )
		{
			board |= square;
		}
		else
		{
			board &= ~square;
		}
	}

	bool Board::GetBit( bitboard board, Square::Square square )
	{
		return ( board & static_cast< bitboard >( square ) ) != 0;
	}

	char Board::GetFenChar( Color::Color color, Piece::Piece pieceType )
	{
		if ( color == Color::White )
		{
			switch ( pieceType )
			{
				case Piece::Pawn: return 'P';
				case Piece::Knight: return 'N';
				case Piece::Rook: return 'R';
				case Piece::Bishop: return 'B';
				case Piece::Queen: return 'Q';
				case Piece::King: return 'K';
				default: return 0;
			}
		}
		else // color == Color::Black
		{
			switch ( pieceType )
			{
				case Piece::Pawn: return 'p';
				case Piece::Knight: return 'n';
				case Piece::Rook: return 'r';
				case Piece::Bishop: return 'b';
				case Piece::Queen: return 'q';
				case Piece::King: return 'k';
				default: return 0;
			}
		}
	}

	// Board Class
	Board::Board( SDL_Renderer *renderer ) :
		Board( FEN_START_BOARD, renderer )
	{}

	Board::Board( const std::string &fen, SDL_Renderer *renderer ) :
		Dirty_( true ),
		Renderer_( renderer ),
		CastlingRights_( 0b0000 ),
		BoardSprite_( renderer ),
		PieceSprites_( renderer ),
		HighlightSprites_( renderer ),
		SelectedSquare_( Square::None )
	{
		// Initialize state
		for ( int color = 0; color < Color::Count; ++color )
		{
			OccupiedSquares_[ color ] = 0ULL;
			for ( int pieceType = 0; pieceType < Piece::Count; ++pieceType )
			{
				PieceBitboards_[ color ][ pieceType ] = 0ULL;
			}
		}

		for ( int i = 0; i < 64; ++i )
		{
			SquareData_[ i ].type = Piece::None;
		}

		std::string::const_iterator it = fen.begin();

		// Refactored FEN Parsing
		ParseFenPiecePlacement( it, fen );
		ParseFenActiveColor( it, fen );
		ParseFenCastlingRights( it, fen );
		ParseFenEnPassant( it, fen );
		ParseFenHalfMoveClock( it, fen );
		ParseFenFullMoveClock( it, fen );

		if ( it != fen.end() )
		{
			throw errors::FenError( fen, "Extra characters found at the end of the FEN string." );
		}
	}

	// The old constructor body is now a set of dedicated functions
	void Board::ParseFenPiecePlacement( std::string::const_iterator &it, const std::string &fen )
	{
		int rank = 7, file = 0;
		int rankSlashCount = 0;

		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;
			if ( c == '/' )
			{
				rankSlashCount++;
				if ( file != 8 )
				{
					std::ostringstream oss;
					oss << "Rank " << ( 8 - rank ) << " has too few or too many squares. Expected 8, found " << file;
					throw errors::FenError( fen, oss.str() );
				}
				rank--;
				file = 0; // Reset file to 0 for the next rank
			}
			else if ( isdigit( c ) )
			{
				int emptySquares = c - '0';
				if ( file + emptySquares > 8 )
				{
					throw errors::FenError( fen, "Too many empty squares specified in rank." );
				}
				file += emptySquares;
			}
			else
			{
				Square::Data newPiece{};
				switch ( c )
				{
					case 'p': newPiece.color = Color::Black; newPiece.type = Piece::Pawn; break;
					case 'r': newPiece.color = Color::Black; newPiece.type = Piece::Rook; break;
					case 'n': newPiece.color = Color::Black; newPiece.type = Piece::Knight; break;
					case 'b': newPiece.color = Color::Black; newPiece.type = Piece::Bishop; break;
					case 'q': newPiece.color = Color::Black; newPiece.type = Piece::Queen; break;
					case 'k': newPiece.color = Color::Black; newPiece.type = Piece::King; break;
					case 'P': newPiece.color = Color::White; newPiece.type = Piece::Pawn; break;
					case 'R': newPiece.color = Color::White; newPiece.type = Piece::Rook; break;
					case 'N': newPiece.color = Color::White; newPiece.type = Piece::Knight; break;
					case 'B': newPiece.color = Color::White; newPiece.type = Piece::Bishop; break;
					case 'Q': newPiece.color = Color::White; newPiece.type = Piece::Queen; break;
					case 'K': newPiece.color = Color::White; newPiece.type = Piece::King; break;
					default:
						throw errors::FenError( fen, "Invalid character in piece placement section." );
				}

				Square::Square newPieceSquare = RFtoSquare( rank, file );
				if ( newPieceSquare != Square::None )
				{
					PlacePiece( newPiece.color, newPiece.type, newPieceSquare );
				}
				else
				{
					throw errors::FenError( fen, "Invalid rank/file combination for placing piece." );
				}
				file++;
			}
			++it;
		}

		if ( rankSlashCount != 7 )
		{
			throw errors::FenError( fen, "Invalid number of rank separators. Expected 7." );
		}
		if ( file != 8 && rank == 0 )
		{
			throw errors::FenError( fen, "Last rank has too few or too many squares. Expected 8." );
		}
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after piece placement section." );
		}
		++it;
	}

	void Board::ParseFenActiveColor( std::string::const_iterator &it, const std::string &fen )
	{
		if ( it == fen.end() ) throw errors::FenError( fen, "FEN string too short. Expected active color." );
		char activeColorChar = *it;
		switch ( activeColorChar )
		{
			case 'w': CurrentSide_ = Color::White; break;
			case 'b': CurrentSide_ = Color::Black; break;
			default:
				throw errors::FenError( fen, "Invalid character for active color." );
		}
		++it;
		if ( it == fen.end() || *it != ' ' ) throw errors::FenError( fen, "Missing space after active color section." );
		++it;
	}

	void Board::ParseFenCastlingRights( std::string::const_iterator &it, const std::string &fen )
	{
		if ( it == fen.end() ) throw errors::FenError( fen, "FEN string too short. Expected castling permissions." );
		CastlingRights_ = 0;
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;
			if ( c == '-' )
			{
				++it;
				break;
			}
			switch ( c )
			{
				case 'K': CastlingRights_ |= WHITE_KINGSIDE_PERMISSION; break;
				case 'Q': CastlingRights_ |= WHITE_QUEENSIDE_PERMISSION; break;
				case 'k': CastlingRights_ |= BLACK_KINGSIDE_PERMISSION; break;
				case 'q': CastlingRights_ |= BLACK_QUEENSIDE_PERMISSION; break;
				default:
					throw errors::FenError( fen, "Invalid character in castling permissions section." );
			}
			++it;
		}
		if ( it == fen.end() || *it != ' ' ) throw errors::FenError( fen, "Missing space after castling permissions section." );
		++it;
	}

	void Board::ParseFenEnPassant( std::string::const_iterator &it, const std::string &fen )
	{
		if ( it == fen.end() ) throw errors::FenError( fen, "FEN string too short. Expected en passant square." );
		if ( *it == '-' )
		{
			EnPassantSquare_ = Square::None;
			++it;
		}
		else
		{
			if ( std::distance( it, fen.end() ) < 2 ) throw errors::FenError( fen, "En passant square string too short." );
			int file, rank;
			char fileChar = *it;
			if ( fileChar >= 'a' && fileChar <= 'h' )
			{
				file = fileChar - 'a'; // Now 0-indexed
			}
			else
			{
				throw errors::FenError( fen, "Unexpected En Passant square file." );
			}
			++it;
			char rankChar = *it;
			if ( rankChar >= '1' && rankChar <= '8' )
			{
				rank = rankChar - '1'; // Now 0-indexed
			}
			else
			{
				throw errors::FenError( fen, "Unexpected En Passant square rank." );
			}
			++it;

			EnPassantSquare_ = RFtoSquare( rank, file );
			if ( EnPassantSquare_ == Square::None ) throw errors::FenError( fen, "Invalid En Passant square." );
		}
		if ( it == fen.end() || *it != ' ' ) throw errors::FenError( fen, "Missing space after En Passant square section." );
		++it;
	}

	void Board::ParseFenHalfMoveClock( std::string::const_iterator &it, const std::string &fen )
	{
		if ( it == fen.end() ) throw errors::FenError( fen, "FEN string too short. Expected half move clock." );
		HalfMoveClock_ = 0;
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;
			if ( !isdigit( c ) ) throw errors::FenError( fen, "Unexpected non-digit character in half move clock." );
			HalfMoveClock_ = HalfMoveClock_ * 10 + static_cast< unsigned long long >( c - '0' );
			++it;
		}
		if ( it == fen.end() || *it != ' ' ) throw errors::FenError( fen, "Missing space after half move clock section." );
		++it;
	}

	void Board::ParseFenFullMoveClock( std::string::const_iterator &it, const std::string &fen )
	{
		if ( it == fen.end() ) throw errors::FenError( fen, "FEN string too short. Expected full move clock." );
		FullMoveClock_ = 0;
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;
			if ( !isdigit( c ) ) throw errors::FenError( fen, "Unexpected non-digit character in full move clock." );
			FullMoveClock_ = FullMoveClock_ * 10 + ( ( static_cast< unsigned long long >( c ) ) - '0' );
			++it;
		}
	}

	Square::Square Board::MousePosToSquare( float x, float y ) const
	{
		x -= RenderSizes_.borderOffsetX;
		y -= RenderSizes_.borderOffsetY;

		// Use floorf() to correctly handle both positive and negative values
		// by always rounding down.
		int r = 7 - static_cast< int >( floorf( y / RenderSizes_.pieceSize ) );
		int f = static_cast< int >( floorf( x / RenderSizes_.pieceSize ) );

		return RFtoSquare( r, f );
	}

	void Board::GenerateLegalMoves()
	{
		LegalMoves_.clear();

		// Get the index of the sqaure (0-63)
		int square_idx = SquareToIndex( SelectedSquare_ );
		if ( square_idx == -1 ) return;

		// Get the board of possibly legal moves - including squares with same colored pieces
		bitboard psuedo_legal_moves = 0;
		switch ( SquareData_[ square_idx ].type )
		{
			case Piece::Rook:
			{
				bitboard occupancy_squares = GetAllOccupiedSquares() & ROOK_MASKS[ square_idx ];
				int magic_idx = ( occupancy_squares * ROOK_MAGIC_NUMBERS[ square_idx ] ) >> ROOK_SHIFTS[ square_idx ];
				psuedo_legal_moves = ROOK_MOVES_TABLE[ square_idx ][ magic_idx ];
				break;
			}
			case Piece::Bishop:
			{
				bitboard occupancy_squares = GetAllOccupiedSquares() & BISHOP_MASKS[ square_idx ];
				int magic_idx = ( occupancy_squares * BISHOP_MAGIC_NUMBERS[ square_idx ] ) >> BISHOP_SHIFTS[ square_idx ];
				psuedo_legal_moves = BISHOP_MOVES_TABLE[ square_idx ][ magic_idx ];
				break;
			}
			default:
				LegalMoves_.clear();
				return;
		}

		int max_num_legal_moves = std::bitset<64>( psuedo_legal_moves ).count();
		LegalMoves_.reserve( max_num_legal_moves );

		for ( int i = 0; i < 64; ++i )
		{
			// If the i'th bit of psuedo_legal_moves is 0 it is illegal
			if ( !( psuedo_legal_moves >> i & 1 ) ) continue;
			// If theres a piece on square i and it is on the same team, skip
			if ( SquareData_[ i ].type != Piece::None && SquareData_[ i ].color == CurrentSide_ ) continue;

			// Else, move is considered legal as of now (check(mate)) coming later
			LegalMoves_.emplace_back( IndexToSquare( i ) );
		}
	}

	void Board::HandleClick()
	{
		// Get the mouse position and convert it to a board square.
		float x, y;
		SDL_GetMouseState( &x, &y );
		Square::Square clicked_square = MousePosToSquare( x, y );

		// If the click is off the board, deselect any selected piece and exit.
		if ( clicked_square == Square::None )
		{
			SelectedSquare_ = Square::None;
			GenerateLegalMoves();
			SetDirty( true );
			return;
		}

		int clicked_square_idx = SquareToIndex( clicked_square );
		const Square::Data &clicked_piece = SquareData_[ clicked_square_idx ];

		// Case 1: No piece is currently selected.
		if ( SelectedSquare_ == Square::None )
		{
			// If the clicked square contains a piece of the current player's color, select it.
			if ( clicked_piece.type != Piece::None && clicked_piece.color == CurrentSide_ )
			{
				SelectedSquare_ = clicked_square;
			}
		}
		// Case 2: A piece is already selected.
		else
		{
			// Check if the player is selecting a different one of their own pieces.
			if ( clicked_piece.type != Piece::None && clicked_piece.color == CurrentSide_ )
			{
				SelectedSquare_ = clicked_square;
			}
			// Otherwise, attempt to move the selected piece.
			else
			{
				// Find the clicked square in the list of legal moves.
				auto it = std::find( LegalMoves_.begin(), LegalMoves_.end(), clicked_square );
				if ( it != LegalMoves_.end() )
				{
					MovePiece( SelectedSquare_, clicked_square );
				}
				// Deselect the piece after a move attempt.
				SelectedSquare_ = Square::None;
			}
		}

		GenerateLegalMoves();
		SetDirty( true );
	}

	void Board::Update( SDL_Event &event )
	{
		switch ( event.type )
		{
			case( SDL_EVENT_MOUSE_BUTTON_DOWN ):
				HandleClick();
		}
	}

	void Board::LoadAssets()
	{
		BoardSprite_.LoadImage( "Assets/Images/ChessboardSprite.png" );
		PieceSprites_.LoadSheet(
			"Assets/Images/PieceSprites.png",
			BOARD_UNSCALED_PIECE_SIZE, BOARD_UNSCALED_PIECE_SIZE,
			Color::Count, Piece::Count
		);
		HighlightSprites_.LoadSheet(
			"Assets/Images/SquareHighlights.png",
			BOARD_UNSCALED_PIECE_SIZE, BOARD_UNSCALED_PIECE_SIZE,
			1, Highlight::Count
		);
	}

	void Board::RenderPieces() const
	{
		for ( int rank = 7; rank >= 0; --rank )
		{
			for ( int file = 0; file < 8; ++file )
			{
				Square::Data piece = SquareData_[ rank * 8 + file ];
				if ( piece.type == Piece::None ) continue;
				int renderY = RenderSizes_.borderOffsetY + ( ( 7 - rank ) * RenderSizes_.pieceSize );
				int renderX = RenderSizes_.borderOffsetX + ( file * RenderSizes_.pieceSize );
				PieceSprites_.RenderFrame( piece.color, piece.type, renderX, renderY, RenderSizes_.pieceSize, RenderSizes_.pieceSize );
			}
		}
	}

	void Board::RenderHighlights() const
	{
		int current_square_idx;
		int rank;
		int file;
		int renderY;
		int renderX;

		if ( SelectedSquare_ != Square::None )
		{
			current_square_idx = SquareToIndex( SelectedSquare_ );

			rank = current_square_idx / 8;
			file = current_square_idx % 8;

			renderY = RenderSizes_.borderOffsetY + ( ( 7 - rank ) * RenderSizes_.pieceSize );
			renderX = RenderSizes_.borderOffsetX + ( file * RenderSizes_.pieceSize );

			HighlightSprites_.RenderFrame( 0, Highlight::Selected, renderX, renderY, RenderSizes_.pieceSize, RenderSizes_.pieceSize );
		}

		for ( auto square : LegalMoves_ )
		{
			current_square_idx = SquareToIndex( square );

			static Highlight::Highlight square_highlight;
			switch ( SquareData_[ current_square_idx ].type )
			{
				case Piece::None:
					square_highlight = Highlight::Legal; break;
				default:
					square_highlight = Highlight::Capture;
			}

			rank = current_square_idx / 8;
			file = current_square_idx % 8;

			renderY = RenderSizes_.borderOffsetY + ( ( 7 - rank ) * RenderSizes_.pieceSize );
			renderX = RenderSizes_.borderOffsetX + ( file * RenderSizes_.pieceSize );

			HighlightSprites_.RenderFrame( 0, square_highlight, renderX, renderY, RenderSizes_.pieceSize, RenderSizes_.pieceSize );
		}
	}

	void Board::UpdateBoardRenderRect()
	{
		int w, h;
		if ( !SDL_GetRenderOutputSize( Renderer_, &w, &h ) )
		{
			throw errors::SDL3Error( "Failed to get render output size.", SDL_GetError() );
		}
		float maxSideLen = std::min( w, h );
		float xMid{ w / 2.0f }, yMid{ h / 2.0f };
		float x0{ xMid - maxSideLen / 2.0f };
		float y0{ yMid - maxSideLen / 2.0f };
		RenderSizes_.rect.x = x0;
		RenderSizes_.rect.y = y0;
		RenderSizes_.rect.w = maxSideLen;
		RenderSizes_.rect.h = maxSideLen;
	}

	void Board::Render()
	{
		if ( !Dirty_ ) return;
		SDL_RenderClear( Renderer_ );

		BoardSprite_.Render( &RenderSizes_.rect );
		RenderPieces();
		RenderHighlights();

		SDL_RenderPresent( Renderer_ );
		Dirty_ = false;
	}

	std::string Board::ToString() const
	{
		std::string boardStr;
		static const char pieceChars[ Color::Count ][ Piece::Count ] = {
			{ 'R', 'B', 'K', 'Q', 'N', 'P' },
			{ 'r', 'b', 'k', 'q', 'n', 'p' }
		};

		for ( int rank = 7; rank >= 0; --rank )
		{
			for ( int file = 0; file < 8; ++file )
			{
				Square::Data piece = SquareData_[ rank * 8 + file ];
				if ( piece.type != Piece::None )
				{
					boardStr += pieceChars[ piece.color ][ piece.type ];
				}
				else
				{
					boardStr += '.';
				}
			}
			boardStr += '\n';
		}
		return boardStr;
	}

	std::string Board::ToFenString() const
	{
		std::string fen;
		std::string piecePlacement;
		int emptySquares = 0;

		for ( int rank = 7; rank >= 0; --rank )
		{
			for ( int file = 0; file < 8; ++file )
			{
				auto currentSquare = RFtoSquare( rank, file );
				char pieceChar = 0;

				for ( int color = 0; color < Color::Count; ++color )
				{
					for ( int pieceType = 0; pieceType < Piece::Count; ++pieceType )
					{
						if ( GetBit( PieceBitboards_[ color ][ pieceType ], currentSquare ) )
						{
							pieceChar = GetFenChar( static_cast< Color::Color >( color ), static_cast< Piece::Piece >( pieceType ) );
							break;
						}
					}
					if ( pieceChar != 0 ) break;
				}

				if ( pieceChar != 0 )
				{
					if ( emptySquares > 0 )
					{
						piecePlacement += std::to_string( emptySquares );
						emptySquares = 0;
					}
					piecePlacement += pieceChar;
				}
				else
				{
					emptySquares++;
				}
			}

			if ( emptySquares > 0 )
			{
				piecePlacement += std::to_string( emptySquares );
				emptySquares = 0;
			}
			if ( rank > 0 ) piecePlacement += "/";
		}
		fen += piecePlacement;
		fen += " ";

		fen += ( CurrentSide_ == Color::White ) ? "w" : "b";
		fen += " ";

		std::string castlingRights;
		if ( CastlingRights_ & WHITE_KINGSIDE_PERMISSION ) castlingRights += "K";
		if ( CastlingRights_ & WHITE_QUEENSIDE_PERMISSION ) castlingRights += "Q";
		if ( CastlingRights_ & BLACK_KINGSIDE_PERMISSION ) castlingRights += "k";
		if ( CastlingRights_ & BLACK_QUEENSIDE_PERMISSION ) castlingRights += "q";
		fen += castlingRights.empty() ? "-" : castlingRights;
		fen += " ";

		if ( EnPassantSquare_ == Square::None )
		{
			fen += "-";
		}
		else
		{
			int bitPosition = SquareToIndex( EnPassantSquare_ );
			if ( bitPosition != -1 )
			{
				int file = bitPosition % 8;
				int rank = bitPosition / 8;
				fen += static_cast< char >( 'a' + file );
				fen += static_cast< char >( '1' + rank );
			}
			else
			{
				fen += "-";
			}
		}
		fen += " ";

		fen += std::to_string( HalfMoveClock_ );
		fen += " ";
		fen += std::to_string( FullMoveClock_ );

		return fen;
	}

	void Board::PlacePiece( Color::Color color, Piece::Piece pieceType, Square::Square square )
	{
		if ( square == Square::None )
		{
			throw std::invalid_argument( "Cannot place piece at Square::None" );
		}

		SetBit( PieceBitboards_[ color ][ pieceType ], square, 1 );
		SetBit( OccupiedSquares_[ color ], square, 1 );

		auto s = Board::SquareToIndex( square );
		SquareData_[ s ].color = color;
		SquareData_[ s ].type = pieceType;
	}

	void Board::RemovePiece( Square::Square square )
	{
		if ( square == Square::None )
		{
			throw std::invalid_argument( "Cannot remove piece at Square::None" );
		}

		auto s = Board::SquareToIndex( square );
		Square::Data piece = SquareData_[ s ];

		SetBit( PieceBitboards_[ piece.color ][ piece.type ], square, 0 );
		SetBit( OccupiedSquares_[ piece.color ], square, 0 );
		SquareData_[ s ].type = Piece::None;
	}

	void Board::MovePiece( Square::Square old_square, Square::Square new_square )
	{
		if ( old_square == Square::None )
		{
			throw std::invalid_argument( "Cannot move piece at Square::None" );
		}
		if ( new_square == Square::None )
		{
			throw std::invalid_argument( "Cannot move piece to Square::None" );
		}

		auto old_s = Board::SquareToIndex( old_square );
		Square::Data old_piece = SquareData_[ old_s ];

		auto new_s = Board::SquareToIndex( new_square );
		Square::Data new_piece_square = SquareData_[ new_s ];

		if ( new_piece_square.type != Piece::None )
		{
			RemovePiece( new_square );
		}
		PlacePiece( old_piece.color, old_piece.type, new_square );
		RemovePiece( old_square );
	}

	bool Board::IsDirty() const
	{
		return Dirty_;
	}

	size_t Board::GetHalfMoveClock() const
	{
		return HalfMoveClock_;
	}

	size_t Board::GetFullMoveClock() const
	{
		return FullMoveClock_;
	}

	Color::Color Board::GetCurrentSide() const
	{
		return CurrentSide_;
	}

	const bitboard &Board::GetOccupiedSquares( Color::Color color ) const
	{
		if ( color >= Color::Count )
		{
			throw std::out_of_range( "Invalid color for GetOccupiedSquares." );
		}
		return OccupiedSquares_[ color ];
	}

	bitboard Board::GetAllOccupiedSquares() const
	{
		return OccupiedSquares_[ Color::White ] | OccupiedSquares_[ Color::Black ];
	}

	const bitboard &Board::GetPieceBitboards( Color::Color color, Piece::Piece pieceType ) const
	{
		if ( color >= Color::Count || pieceType >= Piece::Count )
		{
			throw std::out_of_range( "Invalid color or piece type for GetPieceBitboards." );
		}
		return PieceBitboards_[ color ][ pieceType ];
	}

	uint8_t Board::GetCastlingRights() const
	{
		return CastlingRights_;
	}

	Square::Square Board::GetEnPassantSquare() const
	{
		return EnPassantSquare_;
	}

	void Board::SetRenderer( SDL_Renderer *renderer )
	{
		this->Renderer_ = renderer;
		UpdateRenderSizes();
		BoardSprite_.SetRenderer( renderer );
		PieceSprites_.SetRenderer( renderer );
		HighlightSprites_.SetRenderer( renderer );
	}

	void Board::SetDirty( bool dirty )
	{
		this->Dirty_ = dirty;
	}

	void Board::UpdateRenderSizes()
	{
		UpdateBoardRenderRect();

		RenderSizes_.scale = ( RenderSizes_.rect.w ) / BOARD_UNSCALED_SIDE_LENGTH;
		RenderSizes_.borderOffsetX = RenderSizes_.scale * BOARD_UNSCALED_BORDER_OFFSET + RenderSizes_.rect.x;
		RenderSizes_.borderOffsetY = RenderSizes_.scale * BOARD_UNSCALED_BORDER_OFFSET + RenderSizes_.rect.y;
		RenderSizes_.pieceSize = RenderSizes_.scale * BOARD_UNSCALED_PIECE_SIZE;
	}
}