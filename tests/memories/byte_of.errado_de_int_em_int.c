int byte_de(const void *p, int k)
{
    const int *b = p;
    return b[k] & 255;
}
