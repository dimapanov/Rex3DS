#pragma once
static Program readProgram(J *response){
 J *list=response?json_object_object_get(response,"records"):NULL;
 if(!list||!json_object_is_type(list,json_type_array)||!json_object_array_length(list))return (Program){0,0};
 J *first=json_object_array_get_idx(list,0);
 const char *app=field(first,"effective_app");
 if(!*app)app=field(first,"app");
 return programFor(app,field(first,"state"));
}
static Program queryProgram(const char *session,const char *block){
 J *obj=blockMethod(session,block,"program_status",NULL);
 Program p=readProgram(obj);
 if(obj)json_object_put(obj);
 return p;
}
