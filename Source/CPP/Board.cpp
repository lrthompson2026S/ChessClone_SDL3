#include <FenError.hpp>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_render.h>
#include <SDL3Error.hpp>
#include <algorithm>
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
#include "Types.hpp"

namespace chessSDL3
{
	using namespace types;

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
			if ( square & ( 1ULL << i ) ) return i;
		}
		return -1;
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
			HalfMoveClock_ = HalfMoveClock_ * 10 + ( c - '0' );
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

	void Board::HandleClick()
	{
		float x, y;
		SDL_GetMouseState( &x, &y );
		auto square = Board::MousePosToSquare( x, y );

		switch ( SelectedSquare_ )
		{
			case Square::None:
				// If clicked square contains piece
				if ( SquareData_[ SquareToIndex( square ) ].type != Piece::None )
				{
					SelectedSquare_ = square;
				}
				break;
			default:
				// If non-board square clicked
				if ( square == Square::None )
				{
					SelectedSquare_ = Square::None;
					break;
				}
		}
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
		SetBit( PieceBitboards_[ color ][ pieceType ], square, true );
		SetBit( OccupiedSquares_[ color ], square, true );
		if ( auto s = Board::SquareToIndex( square ); s != -1 )
		{
			SquareData_[ s ].color = color;
			SquareData_[ s ].type = pieceType;
		}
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