import runpy

def run_module_code(code, init_globals=None,
                    mod_name=None, mod_spec=None,
                    pkg_name=None, script_name=None):
    
    runpy._run_module_code(code, init_globals, mod_name,
                            mod_spec, pkg_name, script_name)
    
def get_code_obj(src_code):
    return compile(src_code, "[imlane_script]", "exec")
    
def run_with_injected_inputs(code_obj, ret_name, **kwargs):
    ret = run_module_code(code_obj, kwargs, "__main__")
    return ret[ret_name]

def run_in_main(code_obj, ret_name):
    def func(**kwargs):
        return run_with_injected_inputs(code_obj, ret_name, kwargs)
    
    return func
