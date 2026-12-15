# Spec Delta

## MODIFIED Requirements

### Requirement: The name of a literal character
The editor SHALL show a literal character as the one character of its
code whether or not the compiler's token list names the word: the list's
entry (the library `libs/literal-library`) when it has one, a built-in
table of 127 one-character names when it has not (standalone TED, a
Blitz 2 without the library). A word `$90cc` with `cc` < $81 SHALL
stay an unknown token.

#### Scenario: No token list
- **WHEN** the editor runs with no token list and a line holds `$90 E9`
- **THEN** it shows `é`, not `?????`

#### Scenario: With the library
- **WHEN** the token list holds the 127 entries of the library and a line holds `$90 E9`
- **THEN** it shows `é`, as without the list
