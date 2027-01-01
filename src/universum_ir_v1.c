#include "reaper/universum_ir_v1.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int bad(ReaperUv1Error *e, ReaperUv1ErrorCode c, size_t f, size_t b, size_t i, const char *m) {
    if (e) { e->code=c; e->function_index=f; e->block_index=b; e->item_index=i; (void)snprintf(e->message,sizeof e->message,"%s",m); }
    return 0;
}
static void clear(ReaperUv1Error *e) { if(e){e->code=REAPER_UV1_OK;e->function_index=e->block_index=e->item_index=0;e->message[0]='\0';} }
static const ReaperUv1Type *type_of(const ReaperUv1Module *m,uint32_t id) {
    for(size_t i=0;i<m->type_count;i++) if(m->types[i].id==id) return &m->types[i];
    return NULL;
}
static const ReaperUv1Source *source_of(const ReaperUv1Module *m,uint32_t id) {
    for(size_t i=0;i<m->source_count;i++) if(m->sources[i].id==id) return &m->sources[i];
    return NULL;
}
static size_t block_of(const ReaperUv1Function *f,uint32_t id) {
    for(size_t i=0;i<f->block_count;i++) if(f->blocks[i].id==id) return i;
    return SIZE_MAX;
}
static int span_ok(const ReaperUv1Module *m,ReaperUv1Span s) {
    const ReaperUv1Source *src=source_of(m,s.source_id);
    return src && s.start<=s.end && s.end<=src->byte_length;
}
static int define(ReaperUv1Workspace *w,size_t *n,const ReaperUv1Value *v,uint32_t block,size_t pos,
                  size_t fi,size_t bi,ReaperUv1Error *e) {
    if(!v) return bad(e,REAPER_UV1_VALUE,fi,bi,pos,"SSA definition is missing");
    if(v->id==0u) return bad(e,REAPER_UV1_VALUE,fi,bi,pos,"SSA value ID zero is reserved");
    if(*n>=REAPER_UNIVERSUM_IR_V1_MAX_VALUES || *n>=w->definition_capacity)
        return bad(e,REAPER_UV1_CAPACITY,fi,bi,pos,"SSA workspace capacity exceeded");
    for(size_t i=0;i<*n;i++) if(w->definitions[i].id==v->id)
        return bad(e,REAPER_UV1_VALUE,fi,bi,pos,"SSA value identifiers must be unique");
    w->definitions[(*n)++]=(ReaperUv1Definition){v->id,v->type_id,block,pos};
    return 1;
}
static const ReaperUv1Definition *value_of(const ReaperUv1Workspace *w,size_t n,uint32_t id) {
    for(size_t i=0;i<n;i++) if(w->definitions[i].id==id) return &w->definitions[i];
    return NULL;
}
static int use_ok(const ReaperUv1Function *f,const ReaperCfgGraph *graph,
                  ReaperUv1Workspace *w,size_t n,size_t fi,size_t bi,size_t pos,
                  uint32_t id,const ReaperUv1Definition **out,ReaperUv1Error *e) {
    const ReaperUv1Definition *d=value_of(w,n,id);
    if(out) *out=NULL;
    if(!d) return bad(e,REAPER_UV1_VALUE,fi,bi,pos,"use references an undefined SSA value");
    if(d->block_id==f->blocks[bi].id) {
        if(d->position>=pos) return bad(e,REAPER_UV1_DOMINANCE,fi,bi,pos,"SSA use must follow its definition");
    } else {
        int yes=0; ReaperCfgDominanceError de;
        if(!reaper_cfg_block_dominates(graph,&w->dominance,d->block_id,
            f->blocks[bi].id,&yes,&de) || !yes)
            return bad(e,REAPER_UV1_DOMINANCE,fi,bi,pos,"SSA definition does not dominate its use");
    }
    if(out) *out=d;
    return 1;
}
static int integer_fits(const ReaperUv1Type *t,int64_t v) {
    if(t->kind!=REAPER_UV1_I) return 0;
    if(t->is_signed) {
        if(t->width==64) return 1;
        int64_t min=-(INT64_C(1)<<(t->width-1u));
        int64_t max=(INT64_C(1)<<(t->width-1u))-1;
        return v>=min && v<=max;
    }
    if(t->width==64) return v>=0;
    return v>=0 && (uint64_t)v<=((UINT64_C(1)<<t->width)-1u);
}
static int verify_function(const ReaperUv1Module *m,const ReaperUv1Function *f,ReaperUv1Workspace *w,
                           size_t fi,ReaperUv1Error *e) {
    if(!f->blocks || !f->block_count || f->block_count>REAPER_UNIVERSUM_IR_V1_MAX_BLOCKS ||
       !type_of(m,f->result_type) || (f->effects&~m->effects) || (f->effects&~REAPER_UNIVERSUM_IR_V1_EFFECT_PANIC))
        return bad(e,REAPER_UV1_FUNCTION,fi,0,0,"function contract, result type or effects are invalid");
    size_t ni=0, nd=0, edge_total=0;
    for(size_t bi=0;bi<f->block_count;bi++) {
        const ReaperUv1Block *b=&f->blocks[bi];
        if((b->param_count&&!b->params)||(b->instruction_count&&!b->instructions)||b->param_count>REAPER_UNIVERSUM_IR_V1_MAX_BLOCK_ARGS ||
           b->instruction_count>REAPER_UNIVERSUM_IR_V1_MAX_INSTRUCTIONS || b->term.edge_count>2 || !span_ok(m,b->term.span))
            return bad(e,REAPER_UV1_BLOCK,fi,bi,0,"malformed block, instruction array or source span");
        for(size_t j=0;j<bi;j++) if(f->blocks[j].id==b->id) return bad(e,REAPER_UV1_BLOCK,fi,bi,0,"duplicate block identifier");
        uint32_t *succ=&w->successors[edge_total]; size_t sn=0;
        for(size_t k=0;k<b->term.edge_count;k++) {
            uint32_t id=b->term.edges[k].target; int dup=0;
            for(size_t q=0;q<sn;q++) if(succ[q]==id) dup=1;
            if(!dup) { if(edge_total+sn>=REAPER_UNIVERSUM_IR_V1_MAX_BLOCKS*2u) return bad(e,REAPER_UV1_CAPACITY,fi,bi,k,"CFG edge workspace exceeded"); succ[sn++]=id; }
        }
        w->blocks[bi]=(ReaperCfgBlock){b->id,sn?succ:NULL,sn}; edge_total+=sn;
    }
    ReaperCfgGraph graph={w->blocks,f->block_count,f->entry_block}; ReaperCfgDominanceError de;
    w->dominance.verified_graph=NULL;
    if(!reaper_cfg_dominators_compute(&graph,&w->dominance,&de)) return bad(e,REAPER_UV1_CFG,fi,de.item_index,0,de.message);
    for(size_t bi=0;bi<f->block_count;bi++) {
        const ReaperUv1Block *b=&f->blocks[bi];
        for(size_t p=0;p<b->param_count;p++) {
            if(!type_of(m,b->params[p].type_id) || !define(w,&nd,&b->params[p],b->id,0,fi,bi,e)) return 0;
        }
        for(size_t ii=0;ii<b->instruction_count;ii++) {
            const ReaperUv1Instruction *in=&b->instructions[ii];
            if(!span_ok(m,in->span) || in->operand_count>2 || (in->effects&~f->effects) || (in->effects&~m->effects))
                return bad(e,REAPER_UV1_EFFECT,fi,bi,ii,"instruction effects, operands or source span are invalid");
            if(in->id==0u) return bad(e,REAPER_UV1_VALUE,fi,bi,ii,"instruction ID zero is reserved");
            if(ni>=w->instruction_capacity || ni>=REAPER_UNIVERSUM_IR_V1_MAX_INSTRUCTIONS || !w->instruction_ids)
                return bad(e,REAPER_UV1_CAPACITY,fi,bi,ii,"instruction-ID workspace exceeded");
            for(size_t q=0;q<ni;q++) if(w->instruction_ids[q]==in->id) return bad(e,REAPER_UV1_VALUE,fi,bi,ii,"duplicate instruction identifier");
            w->instruction_ids[ni++]=in->id;
            const ReaperUv1Type *rt=type_of(m,in->result.type_id);
            if(!rt || !define(w,&nd,&in->result,b->id,ii+1u,fi,bi,e)) return 0;
            const ReaperUv1Definition *a=NULL,*z=NULL;
            for(size_t q=0;q<in->operand_count;q++) if(!use_ok(f,&graph,w,nd,fi,bi,ii+1u,in->operands[q],q?&z:&a,e)) return 0;
            switch(in->opcode) {
            case REAPER_UV1_CONST_INT:
                if(in->operand_count || !integer_fits(rt,in->integer)) return bad(e,REAPER_UV1_OPCODE,fi,bi,ii,"const.int literal does not fit its integer result type");
                break;
            case REAPER_UV1_CONST_BOOL:
                if(in->operand_count || rt->kind!=REAPER_UV1_BOOL || in->boolean>1) return bad(e,REAPER_UV1_OPCODE,fi,bi,ii,"const.bool requires a boolean result and a 0/1 literal");
                break;
            case REAPER_UV1_COPY:
                if(in->operand_count!=1 || !a || a->type_id!=in->result.type_id) return bad(e,REAPER_UV1_OPCODE,fi,bi,ii,"value.copy requires one operand of the result type");
                break;
            case REAPER_UV1_ADD_CHECKED:
                if(in->operand_count!=2 || !a || !z || a->type_id!=z->type_id || a->type_id!=in->result.type_id || rt->kind!=REAPER_UV1_I || !(in->effects&REAPER_UNIVERSUM_IR_V1_EFFECT_PANIC))
                    return bad(e,REAPER_UV1_OPCODE,fi,bi,ii,"arith.add.checked requires matching integers and declares panic");
                break;
            default: return bad(e,REAPER_UV1_OPCODE,fi,bi,ii,"opcode is not admitted by scalar.cfg.reference.v1");
            }
        }
    }
    for(size_t bi=0;bi<f->block_count;bi++) {
        const ReaperUv1Block *b=&f->blocks[bi]; const ReaperUv1Terminator *t=&b->term; size_t pos=b->instruction_count+1u;
        if(!span_ok(m,t->span) || (t->effects&~f->effects) || (t->effects&~m->effects)) return bad(e,REAPER_UV1_EFFECT,fi,bi,pos,"terminator effects or source span are invalid");
        const ReaperUv1Definition *v=NULL;
        if(t->kind==REAPER_UV1_RETURN) {
            if(t->edge_count || (t->value==0 ? type_of(m,f->result_type)->kind!=REAPER_UV1_UNIT : 0)) return bad(e,REAPER_UV1_TERMINATOR,fi,bi,pos,"return value shape does not match function result");
            if(t->value && (!use_ok(f,&graph,w,nd,fi,bi,pos,t->value,&v,e) || v->type_id!=f->result_type)) return bad(e,REAPER_UV1_TERMINATOR,fi,bi,pos,"return value type does not match function result");
        } else if(t->kind==REAPER_UV1_BRANCH || t->kind==REAPER_UV1_COND) {
            size_t want=t->kind==REAPER_UV1_BRANCH?1u:2u;
            if(t->edge_count!=want || (t->kind==REAPER_UV1_BRANCH && t->value)) return bad(e,REAPER_UV1_TERMINATOR,fi,bi,pos,"branch successor count or operands are invalid");
            if(t->kind==REAPER_UV1_COND) {
                if(!use_ok(f,&graph,w,nd,fi,bi,pos,t->value,&v,e) || type_of(m,v->type_id)->kind!=REAPER_UV1_BOOL) return bad(e,REAPER_UV1_TERMINATOR,fi,bi,pos,"conditional branch requires a boolean value");
            }
            for(size_t k=0;k<want;k++) {
                const ReaperUv1Edge *edge=&t->edges[k]; size_t ti=block_of(f,edge->target);
                if(ti==SIZE_MAX) return bad(e,REAPER_UV1_EDGE,fi,bi,k,"edge target does not exist");
                const ReaperUv1Block *target=&f->blocks[ti];
                if(edge->arg_count!=target->param_count || edge->arg_count>REAPER_UNIVERSUM_IR_V1_MAX_BLOCK_ARGS) return bad(e,REAPER_UV1_EDGE,fi,bi,k,"edge argument count differs from target parameters");
                for(size_t q=0;q<edge->arg_count;q++) {
                    const ReaperUv1Definition *arg=NULL;
                    if(!use_ok(f,&graph,w,nd,fi,bi,pos,edge->args[q],&arg,e) || arg->type_id!=target->params[q].type_id) return bad(e,REAPER_UV1_EDGE,fi,bi,q,"edge argument is unavailable or has the wrong type");
                }
            }
        } else if(t->kind!=REAPER_UV1_UNREACHABLE || t->edge_count || t->value) return bad(e,REAPER_UV1_TERMINATOR,fi,bi,pos,"terminator is not admitted by scalar profile");
    }
    w->dominance.verified_graph=NULL; w->dominance.verified_block_count=0;
    return 1;
}

void reaper_universum_ir_v1_workspace_init(ReaperUv1Workspace *w,ReaperUv1Definition *defs,size_t dc,
    uint32_t *ids,size_t ic,uint8_t *reach,uint8_t *dom,uint8_t *scratch,size_t *stack,
    size_t bc,size_t mc,size_t sc) {
    if(!w) return;
    memset(w,0,sizeof *w);
    w->definitions=defs;
    w->definition_capacity=dc;
    w->instruction_ids=ids;
    w->instruction_capacity=ic;
    w->dominance=(ReaperCfgDominanceWorkspace){reach,dom,scratch,stack,bc,mc,sc,NULL,0};
}
int reaper_universum_ir_v1_verify(const ReaperUv1Module *m,ReaperUv1Workspace *w,ReaperUv1Error *e) {
    clear(e);
    if(!m || !w) return bad(e,REAPER_UV1_ARGUMENT,0,0,0,"module and caller workspace are required");
    if(!m->types || !m->type_count || m->type_count>REAPER_UNIVERSUM_IR_V1_MAX_TYPES ||
       !m->sources || !m->source_count || m->source_count>REAPER_UNIVERSUM_IR_V1_MAX_SOURCES ||
       !m->functions || !m->function_count || m->function_count>REAPER_UNIVERSUM_IR_V1_MAX_FUNCTIONS ||
       !m->entry_points || !m->entry_point_count || m->entry_point_count>m->function_count ||
       !w->definitions || !w->instruction_ids)
        return bad(e,REAPER_UV1_CAPACITY,0,0,0,"module tables or caller workspaces are missing or exceed profile bounds");
    if(m->effects&~REAPER_UNIVERSUM_IR_V1_EFFECT_PANIC) return bad(e,REAPER_UV1_EFFECT,0,0,0,"module declares unsupported effects");
    for(size_t i=0;i<m->type_count;i++) {
        const ReaperUv1Type *t=&m->types[i];
        if((unsigned)t->kind>(unsigned)REAPER_UV1_UNIT ||
           (t->kind==REAPER_UV1_I && (!t->width || t->width>64 || t->is_signed>1)) ||
           (t->kind!=REAPER_UV1_I && (t->width || t->is_signed)))
            return bad(e,REAPER_UV1_TYPE,0,0,i,"type descriptor is invalid for scalar profile");
        for(size_t j=0;j<i;j++) if(m->types[j].id==t->id) return bad(e,REAPER_UV1_TYPE,0,0,i,"type IDs must be unique");
    }
    for(size_t i=0;i<m->source_count;i++) for(size_t j=0;j<i;j++) if(m->sources[j].id==m->sources[i].id) return bad(e,REAPER_UV1_SOURCE,0,0,i,"source IDs must be unique");
    for(size_t i=0;i<m->function_count;i++) {
        for(size_t j=0;j<i;j++) if(m->functions[j].id==m->functions[i].id) return bad(e,REAPER_UV1_FUNCTION,i,0,0,"function IDs must be unique");
        int valid=verify_function(m,&m->functions[i],w,i,e);
        w->dominance.verified_graph=NULL;
        w->dominance.verified_block_count=0u;
        if(!valid) return 0;
    }
    for(size_t i=0;i<m->entry_point_count;i++) {
        int found=0; for(size_t j=0;j<m->function_count;j++) if(m->entry_points[i]==m->functions[j].id) found=1;
        if(!found) return bad(e,REAPER_UV1_ENTRY,0,0,i,"module entry point references an unknown function");
        for(size_t j=0;j<i;j++) if(m->entry_points[j]==m->entry_points[i])
            return bad(e,REAPER_UV1_ENTRY,0,0,i,"module entry points must be unique");
    }
    clear(e); return 1;
}
const char *reaper_universum_ir_v1_error_name(ReaperUv1ErrorCode c) {
    static const char *const names[]={"UNIV-IR-E0000","UNIV-IR-E0001","UNIV-IR-E0002","UNIV-IR-E0111","UNIV-IR-E0400","UNIV-IR-E0108","UNIV-IR-E0303","UNIV-IR-E0305","UNIV-IR-E0315","UNIV-IR-E0318","UNIV-IR-E0307","UNIV-IR-E0120","UNIV-IR-E0312","UNIV-IR-E0314","UNIV-IR-E0329"};
    return (unsigned)c<sizeof names/sizeof names[0]?names[c]:"UNIV-IR-E0999";
}
