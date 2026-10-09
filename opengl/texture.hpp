
#pragma once

class Texture final
{
private:
    unsigned int m_ID = 0u;

public:
    Texture(int width, int height);

    ~Texture() noexcept;

    // void Bind(unsigned int unit) const noexcept;

    void BindImage(unsigned int unit) const noexcept;
    void BindSampler(unsigned int unit) const noexcept;
};