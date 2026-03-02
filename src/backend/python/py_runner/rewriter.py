import ast
import importlib

# Perform dependancy detection
try:
    unparse = ast.unparse
except AttributeError as error:
    try:
        astor = importlib.import_module("astor")
        unparse = astor.to_source
    except ImportError as error:
        print(error)
        print("Please install astor")
        raise error


class ScriptFuncRewriter(ast.NodeTransformer):

    def __init__(self, ret_name: str):
        super().__init__()
        self.ret_name = ret_name
        self.is_nested = False
        self.in_class = False

    def visit_Return(self, node):
        if not self.in_class:
            ret_assign = ast.Assign(
                targets=[ast.Name(id=self.ret_name, ctx=ast.Store())],
                value=node.value
            )

        return [ret_assign]

    def visit_FunctionDef(self, node):
        if self.is_nested:
            return node
        
        self.is_nested = True
        self.generic_visit(node)
        self.is_nested = False

        return node
    
    def visit_ClassDef(self, node):
        self.in_class  = True
        self.generic_visit(node)
        self.in_class = False
    
    def visit_AsyncFunctionDef(self, node):
        raise NotImplementedError("IMlane do not support async function.")


def rewrite_script(code, ret_name):
    tree = ast.parse(code)

    module_body = tree.body

    # wrap the script code with a function def to make the f* python compiler happy
    if len(module_body) > 1:
        tree = ast.FunctionDef("_temp_function", ast.arguments(
            posonlyargs=[],
            args=[],
            vararg=None,
            kwonlyargs=[],
            kw_defaults=[],
            kwarg=None,
            defaults=[]
        ), module_body, [])
    else:
        if module_body[0] is not ast.FunctionDef:
            raise TypeError("Unsupported code type.")
    
    ast.fix_missing_locations(tree)

    rewriter = ScriptFuncRewriter(ret_name)

    rewriter.visit(tree)
    ast.fix_missing_locations(tree)

    rewritten = ""
    for stat in tree.body:
        rewritten += unparse(stat)

    return rewritten

def extract_func_args(func_ast: ast.FunctionDef):
    arg_names = []
    for elem in func_ast.args.args:
        arg_names.append(elem.arg)

    # only support python function call with positional args
    # TODO: add full python function call convention.
    return {
        "positional_args": arg_names,
        "variable_args": None,
        "kwargs": None,
    }


if __name__ == "__main__":

    my_code =  '''
import ast
def inside_func(x):
    return x + 1
if x < 0:
    return 0
elif y < 0:
    return 1
else:
    return x + y
'''

    ret_code = '''
import ast
def inside_func(x):
    return x + 1
if x < 0:
    ret = 0
elif y < 0:
    ret = 1
else:
    ret = x + y
    '''

    tree = ast.parse(ret_code)
    module_body = tree.body
    extract_func_args(module_body[1])
