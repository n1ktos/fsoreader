# fsoreader
my copy of json, api in c 

tokenizacja pola: INDENT COLON INDENT EQ_SIGN NUMBER SEMICLON
pierwszy indent to nazwa pola, dwukropek to przerywnik, drugi indent to typ
EQ_SIGN to przerywnik, NUMBER to wartość liczbowa, SEMICOLON oznacza koniec pola
dostępne typy to: 
(n) NUMBER (każda liczba jest traktowana jako double),
(s) STRING (mieści się między cudzysłowiami),
(f) STRUKTURA FSO (jest to zagnieżdżenie struktury),
(przedrostek l) LISTA (jest nieograniczona ilość l jako przedrostek, oznacza to że to jest tablica wielowymiarowa, o oznaczonym typie)
elementy tablic STRUKTUR FSO nie potrzebują nazw, więc po prostu są pisane w {} bez poprzedzającej nazwy
tablice są zawierane w [[1,2],[3,4]] to jest tablica lln
rozpoznawane tokeny to: INDENT, COLON, EQ_SIGN,LEFT_SQUARE_BRACKET, RIGHT_SQUARE_BRACKET, LEFT_CURLY_BRACE,RIGHT_CURLY_BRACE, SEMICOLON, NUMBER, STRING, DOUBLE_SLASH, UNDEFINED
