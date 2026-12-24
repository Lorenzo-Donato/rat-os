int byte_de(const void *p, int k)
{
    int b = *((const char *)p + k);
    return b < 0 ? b + 256 : b;
}
