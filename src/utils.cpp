#include <cstring>
#include <string.h>
#include <unistd.h>
#include <utils.h>
#include <yder.h>
#include <stddef.h>
#include <cstdlib>

/* Remove escape characters for display */
char* remove_escape_char( char* s, size_t len ){
	char* out = (char*)calloc( len + 1, sizeof(char) );
	if( nullptr == out ){
		y_log_message( Y_LOG_LEVEL_ERROR, "Could not allocate memory for escape character fix string" );
		return nullptr;
	}
	char* itr = out;
	for( size_t i = 0; i < len; i++){
		if( (s[i] == '\\') && ((i+1) < len) ){
			switch( s[i] ){
				case '{':
				case '}':
				case '[':
				case ']':
				case '+':
				case '-':
				case '/':
				case '\\':
					/* FALLTHRU */
					/* Correct output to ignore copying this part of data */
					break;

				default:
					/* Copy data over */	
					*itr = s[i];
					itr++;
					break;
			}
		}
		else {
			*itr = s[i];
			itr++;
		}
	}
	int newlen = strnlen( out, len );	
	if( strnlen( out, len ) < len ){
		/* Unallocate some memory, don't need it */
		out = (char*)realloc( out, newlen + 1 );
	}

	y_log_message( Y_LOG_LEVEL_DEBUG, "String with removed escape characters: %s", out);
	return out;

}

/* Useful for sanitizing search string for redis */
char* sanitize_redis_string(  char* s ){
	int required_escapes = 0;
	char* out = nullptr;
	for( unsigned int i = 0; i < strnlen( s, 1024 ); i++){
		/* Check if is in list of characters required for escaping */
		switch( s[i] ){
			case '{':
			case '}':
			case '[':
			case ']':
			case '+':
			case '-':
			case '/':
				/* FALLTHRU */
				/* Needs to be escaped */
				required_escapes++;
				break;

			default:
				/* Do nothing */
				break;

		}
	}

	if( required_escapes > 0 ) {
		out = (char*)calloc( strnlen( s, 1024 ) + 1 + required_escapes, sizeof( char ) );
		if( nullptr == out ){
			y_log_message( Y_LOG_LEVEL_ERROR, "Could not allocate memory for sanitized string");
			return nullptr;
		}

		/* Copy over data that is needed, with escape characters */
		unsigned int new_idx = 0;
		for( unsigned int i = 0; i < strnlen( s, 1024 ); i++){
			/* Check if is in list of characters required for escaping */
			switch( s[i] ){
				case '{':
				case '}':
				case '[':
				case ']':
				case '+':
				case '-':
				case '/':
					/* FALLTHRU */
					/* Needs to be escaped; add escaped character */
					out[new_idx] = '\\';
					new_idx++;
					break;
	
				default:
					/* Do nothing */
					break;
	
			}
			out[new_idx] = s[i];
			new_idx++;
		}
	}
	else{
		out = s;
	}

	y_log_message( Y_LOG_LEVEL_DEBUG, "Sanitized string: %s", out ); 
	return out;
}