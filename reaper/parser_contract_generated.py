"""Generated from grammar/reaper_frontend_contract.v1.json. Do not edit."""
from __future__ import annotations

import json

MAX_BLOCK_DEPTH = 256
MAX_EXPRESSION_DEPTH = 256
MAX_PATTERN_DEPTH = 128
MAX_TYPE_DEPTH = 128
RECOVERY_DEFAULT_DIAGNOSTICS = 64
RECOVERY_MAX_DIAGNOSTICS = 256

PRECEDENCE_V1 = json.loads('{"::":1,"->":1,"??":2,"=+":2,"=$=":2,"OR":3,"AND":4,"==":5,"!=":5,"<":5,"<=":5,">":5,">=":5,"IN":5,"..":6,"..=":6,"..<":6,"++":7,"+":8,"-":8,"+-":8,"*":9,"/":9,"//":9,"%":9,"**":10}')
PRECEDENCE_V2 = json.loads('{"::":1,"??":2,"=+":2,"=$=":2,"OR":3,"AND":4,"==":5,"!=":5,"<":6,"<=":6,">":6,">=":6,"..":7,"..<":7,"..=":7,"++":8,"+":9,"-":9,"+-":9,"--":9,"*":10,"/":10,"//":10,"%":10,"**":11,"IN":6}')
RIGHT_ASSOCIATIVE_V1 = frozenset(json.loads('["**","??","=+","=$="]'))
RIGHT_ASSOCIATIVE_V2 = frozenset(json.loads('["**","??","=+","=$="]'))

def is_right_associative(operator: str, grammar_id: str) -> bool:
    if grammar_id == "reaper-expressive-v2":
        return operator in RIGHT_ASSOCIATIVE_V2
    return operator in RIGHT_ASSOCIATIVE_V1
