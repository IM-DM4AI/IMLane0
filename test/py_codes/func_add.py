import pyarrow as pa
import pandas as pd

def func_add(data):
    a = data.to_pandas()
    res = a.iloc[:,0] + a.iloc[:,1]
    # print(len(df))
    df = pd.DataFrame(res, columns=['res'])
    return pa.Table.from_pandas(df)
