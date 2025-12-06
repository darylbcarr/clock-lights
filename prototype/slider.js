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
        
        // Calculate exact thumb position
        const thumbPosition = percentage;
        
        // Update bar width to match thumb position exactly
        bar.style.width = `${thumbPosition}%`;
        display.textContent = value;
        
        // Update colors
        let color;
        if (value < 33) {
            color = '#FF5722'; // Orange
        } else if (value < 66) {
            color = '#FFC107'; // Yellow
        } else {
            color = '#4CAF50'; // Green
        }
        
        // Apply colors
        bar.style.backgroundColor = color;
        display.style.color = color;
        slider.style.setProperty('--thumb-color', color);
    }
});