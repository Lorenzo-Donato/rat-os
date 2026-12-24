int byte_de(const void *p, int k)
{
    const char *b = p;
    return b[k] & 255;
}
