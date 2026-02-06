#pragma once
class Font
{
public:
	Font(const char* szFontName, int iSize)
		: m_pFont(NULL)
		, m_iFontSize(iSize)
	{
		m_szFontName = new char[ strlen(szFontName)+1 ];
		strcpy( m_szFontName, szFontName );
	}
	~Font()
	{
		if ( m_pFont != NULL )
		{
			printf( "Free font: %d point %s\n", m_iFontSize, m_szFontName );
			TTF_CloseFont( m_pFont );
		}
		if ( m_szFontName != NULL )
		{
			delete[] m_szFontName;
		}
	}
	TTF_Font* getTTFFont() { return m_pFont; }
	const char* getName() { return m_szFontName; }
	int getSize() { return m_iFontSize; }
	friend class FontManager;
protected:
	TTF_Font* m_pFont;
	char* m_szFontName;
	int m_iFontSize;
};
class FontManager
{
public:
	FontManager( void );
	~FontManager( void );
	Font* getFont( const char* szFontName, int iFontSize );
	void loadFonts();
protected:
	int m_iFontCount;
	int m_iArraySize;
	Font** m_pArrayFonts;
	bool m_bInitialised;
};
