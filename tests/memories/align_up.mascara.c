int alinha(int n, int a)
{
    return (n + a - 1) & ~(a - 1);
}
