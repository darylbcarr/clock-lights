document.addEventListener('DOMContentLoaded', function() {
    const sliders = document.querySelectorAll('.slider-input');
    
    sliders.forEach(slider => {
        const sliderWrapper = slider.closest('.slider-wrapper');
        const sliderBar = sliderWrapper.querySelector('.slider-bar');
        const valueDisplay = sliderWrapper.querySelector('.slider-value');
        
        // Initialize
        updateSlider(slider, sliderBar, valueDisplay);
        
        // Update on input
        slider.addEventListener('input', function() {
            updateSlider(this, sliderBar, valueDisplay);
        });
    });
    
function updateSlider(slider, bar, display) {
    const value = parseInt(slider.value);
    const min = parseInt(slider.min) || 0;
    const max = parseInt(slider.max) || 100;
    const percentage = (value - min) / (max - min) * 100;
    
    // Get the slider's total width (minus thumb width)
    const sliderWidth = slider.offsetWidth - 20; // 20px = thumb width
    
    // Calculate the exact pixel position where thumb center should be
    const thumbPosition = (percentage / 100) * sliderWidth;
    
    // Set bar width to end at thumb's center point
    bar.style.width = `${thumbPosition + 10}px`; // 10px = half thumb width
    
    display.textContent = value;
    
    // Color logic remains the same
    let color;
    if (value < 33) color = '#FF5722';
    else if (value < 66) color = '#FFC107';
    else color = '#4CAF50';
    
    bar.style.backgroundColor = color;
    display.style.color = color;
    slider.style.setProperty('--thumb-color', color);
}});