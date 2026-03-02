class ActorWrapper:
    '''
    A simple actor wrapper to wrap functions as actors.
    Used in Ray runtime.
    '''
    def __init__(self, func):
        self.func = func

    def __call__(self, *args, **kwds):
        return self.func(*args, **kwds)


class AsyncActorWrapper:
    '''
    A simple async actor wrapper to wrap functions as async actors.
    Used in Ray runtime.
    '''
    def __init__(self, func):
        self.func = func

    async def __call__(self, *args, **kwds):
        return await self.func(*args, **kwds)
