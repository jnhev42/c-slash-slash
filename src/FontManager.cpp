#include "header.h"
#include "FontManager.h"
template <class T>
T* growArrayOfObjects(T* pOldArray, int& iSize, int iGrowBy)
{
	T* pNewArray = new T[iSize + iGrowBy];
	if (pOldArray != nullptr)
	{
		for (int i = 0; i < iSize; i++)
		{
			pNewArray[i] = pOldArray[i];
		}
		delete[] pOldArray;
	}
	iSize += iGrowBy;
	return pNewArray;
}
FontManager::FontManager(void)
: m_iFontCount(0)
, m_pArrayFonts(NULL)
, m_iArraySize(0)
, m_bInitialised(false)
{
	m_iArraySize = 20;
	m_pArrayFonts = new Font*[ m_iArraySize ];
}
FontManager::~FontManager(void)
{
	for ( int i = 0; i < m_iFontCount ; i++ )
		delete m_pArrayFonts[i];
	delete [] m_pArrayFonts;
}
Font* FontManager::getFont(const char* szFontName, int iFontSize)
{
	for ( int i = 0 ; i < m_iFontCount ; i++ )
		if ( (m_pArrayFonts[i]->getSize() == iFontSize)
				&& strcmp(m_pArrayFonts[i]->getName(), szFontName ) == 0 )
			return m_pArrayFonts[i];
	if ( (m_iFontCount+1) > m_iArraySize )
		m_pArrayFonts = growArrayOfObjects( m_pArrayFonts, m_iArraySize, 10 );
	printf( "Loading font: %d point %s\n", iFontSize, szFontName );
	m_pArrayFonts[m_iFontCount++] = new Font( szFontName,iFontSize );
	if ( m_bInitialised ) 
	{
		m_pArrayFonts[m_iFontCount - 1]->m_pFont = TTF_OpenFont( szFontName,iFontSize );
	}
	if ( m_pArrayFonts[m_iFontCount - 1]->m_pFont == NULL )
	{
		printf( "Font loading failed.\n" );
	}
	return m_pArrayFonts[m_iFontCount-1];
}
void FontManager::loadFonts()
{
	m_bInitialised = true; 
	for ( int i = 0 ; i < m_iFontCount ; i++ )
	{
		Font* pFont = m_pArrayFonts[i];
		if ( pFont->getTTFFont() == NULL )
			pFont->m_pFont = TTF_OpenFont( pFont->getName(), pFont->getSize() );
	}
}
