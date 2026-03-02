from typing import Callable
import abc

class IMUDF:
    '''
    A class to represent a user-defined function (UDF) with execution metadata.
    '''
    def __init__(self, udf_func: Callable, instances: int = 0, batch_size: int = 0):
        self.udf_func = udf_func
        self.instances = instances
        self.batch_size = batch_size

    def __call__(self, *args, **kwargs):
        return self.udf_func(*args, **kwargs)
    
    @property
    def wrapped_func(self) -> Callable:
        return self.udf_func
    
class IMModule(abc.ABC):
    '''
    A class to represent a module containing UDFs.
    '''
    def __init__(self):
        pass

    def __call__(self, *args, **kwargs):
        self.compute(*args, **kwargs)
    
    @abc.abstractmethod
    def compute(self, *args, **kwargs):
        raise NotImplementedError("Subclasses should implement this method.")
    
class AsyncIMModule(abc.ABC):
    '''
    A class to represent an asynchronous module containing UDFs.
    '''
    def __init__(self):
        pass

    async def __call__(self, *args, **kwargs):
        await self.compute(*args, **kwargs)
    
    @abc.abstractmethod
    async def compute(self, *args, **kwargs):
        raise NotImplementedError("Subclasses should implement this method.")

def udf(instances: int = 0, batch_size: int = 0):
    '''
    A decorator to define a user-defined function (UDF) with specified execution metadata.
    '''
    def decorator(func: Callable):
        return IMUDF(func, instances, batch_size)
    return decorator

if __name__ == "__main__":
    # Example usage
    @udf(instances=2)
    def sample_udf(x):
        return x * 2

    print(f"UDF Instances: {sample_udf.instances}")  # Should print 2
    print(f"UDF Result: {sample_udf(10)}")  # Should print 20

    @udf(instances=3)
    class AnotherUDF(IMModule):
        def __init__(self, y):
            self.y = y

        def compute(self):
            return self.y + 5

    another_udf_instance = AnotherUDF(10)
    print(f"Another UDF Result: {another_udf_instance.compute()}")  # Should print 15    
