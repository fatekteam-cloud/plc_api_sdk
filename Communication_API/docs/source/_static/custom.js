// custom.js - Detect index page and add class

document.addEventListener('DOMContentLoaded', function() {
    // Multiple detection methods
    const url = window.location.pathname;
    const isIndex = url.endsWith('/') || 
                   url.endsWith('/index.html') ||
                   url.includes('index.html');
    
    const hasLandingContainer = document.querySelector('.landing-container') !== null;
    
    if (isIndex || hasLandingContainer) {
        document.body.classList.add('index-page');
        
        // Force inline styles for aggressive hiding
        const sidebar = document.querySelector('.sidebar-drawer');
        if (sidebar) {
            sidebar.style.cssText = 'display: none !important; visibility: hidden !important; width: 0 !important; flex: 0 0 0 !important;';
        }
        
        const toc = document.querySelector('.toc-drawer');
        if (toc) {
            toc.style.cssText = 'display: none !important; visibility: hidden !important;';
        }
        
        const main = document.querySelector('.main');
        if (main) {
            main.style.cssText = 'width: 100% !important; max-width: 100% !important; flex: 1 1 100% !important;';
        }
        
        console.log('✓ Index page detected - sidebar hidden, main expanded');
    }
});

// ============================================================
// Keep Sidebar Scroll Position on Navigation
// ============================================================
document.addEventListener("DOMContentLoaded", function() {
    const sidebar = document.querySelector('.sidebar-scroll');
    
    if (sidebar) {
        // 1. Restore scroll position if it exists in session storage
        const savedScrollPos = sessionStorage.getItem('sidebarScrollPos');
        if (savedScrollPos !== null) {
            sidebar.scrollTop = parseInt(savedScrollPos, 10);
        }

        // 2. Save scroll position when a link in the sidebar is clicked
        const sidebarLinks = document.querySelectorAll('.sidebar-tree a');
        sidebarLinks.forEach(link => {
            link.addEventListener('click', function() {
                sessionStorage.setItem('sidebarScrollPos', sidebar.scrollTop);
            });
        });
        
        // 3. Also save scroll position when the page is about to unload (backup)
        window.addEventListener('beforeunload', function() {
            sessionStorage.setItem('sidebarScrollPos', sidebar.scrollTop);
        });
    }
});